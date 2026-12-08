// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

// [Stingor] La garde-robe : porter un look débloqué de la collection, sans
// l'objet (armory_wardrobe.hpp).

#include "armory_wardrobe.hpp"

#include <algorithm> // std::find
#include <cstdlib> // strtoul
#include <map>
#include <set>
#include <string>
#include <unordered_map>

#include <common/nullpo.hpp>
#include <common/showmsg.hpp>
#include <common/sql.hpp>
#include <common/timer.hpp> // INFINITE_TICK
#include <common/utilities.hpp> // vector_exists, vector_erase_if_exists

#include "clif.hpp" // clif_hat_effect_single, clif_moonclient_armory_look_worn
#include "itemdb.hpp"
#include "map.hpp" // mmysql_handle, map_getmapflag
#include "pc.hpp"
#include "script.hpp" // script_get_constant, add_str
#include "status.hpp" // sc_start, status_change_end
#include "style_layers.hpp" // hat_effects_of_items, style_layers_look_changed

/// Faux tant que le démarrage n'a pas vu ce dont la garde-robe dépend.
static bool armory_wardrobe_ready = false;

/// Ce que chaque place est, pour la vue et pour le styliste.
struct s_armory_wardrobe_slot_def {
	e_armory_wardrobe_place place;
	uint32 floor;            ///< l'étage de coiffe de costume (EQP_COSTUME_HEAD_*) ; 0 pour la cape
	const char* transmog;    ///< la variable du styliste pour cet étage ; nullptr pour la cape
	int32 equip_index;       ///< l'emplacement que le styliste nomme (EQI_HEAD_*) ; -1 pour la cape
};

static const s_armory_wardrobe_slot_def ARMORY_WARDROBE_SLOT_DEFS[ARMORY_WARDROBE_SLOTS] = {
	{ ARMORY_WARDROBE_PLACE_LOW, EQP_COSTUME_HEAD_LOW, "TransmogLow", EQI_HEAD_LOW },
	{ ARMORY_WARDROBE_PLACE_GARMENT, 0, nullptr, -1 },
	{ ARMORY_WARDROBE_PLACE_TOP, EQP_COSTUME_HEAD_TOP, "TransmogTop", EQI_HEAD_TOP },
	{ ARMORY_WARDROBE_PLACE_MID, EQP_COSTUME_HEAD_MID, "TransmogMid", EQI_HEAD_MID },
};

bool armory_wardrobe_enabled( void ){
	return armory_wardrobe_ready && armory_look_enabled();
}

/// La table des places a-t-elle (char_id, place) pour seule clé unique ? Sans
/// elle, porter un look ajouterait une ligne au lieu de remplacer la place.
static bool armory_wardrobe_key_holds( std::string& why ){
	if( Sql_QueryStr( mmysql_handle, "SHOW INDEX FROM `armory_look_worn`" ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		why = "its keys cannot be read";
		return false;
	}

	std::map<std::string, std::set<std::string>> unique_keys;

	// SHOW INDEX : Table, Non_unique, Key_name, Seq_in_index, Column_name.
	while( Sql_NextRow( mmysql_handle ) == SQL_SUCCESS ){
		char* non_unique = nullptr;
		char* key_name = nullptr;
		char* column = nullptr;

		if( Sql_GetData( mmysql_handle, 1, &non_unique, nullptr ) == SQL_SUCCESS && non_unique != nullptr && non_unique[0] == '0' &&
			Sql_GetData( mmysql_handle, 2, &key_name, nullptr ) == SQL_SUCCESS && key_name != nullptr &&
			Sql_GetData( mmysql_handle, 4, &column, nullptr ) == SQL_SUCCESS && column != nullptr ){
			unique_keys[key_name].insert( column );
		}
	}

	Sql_FreeResult( mmysql_handle );

	const std::set<std::string> key = { "char_id", "place" };

	if( unique_keys.empty() ){
		why = "no unique key on (char_id, place)";
		return false;
	}

	for( const auto& unique_key : unique_keys ){
		if( unique_key.second != key ){
			why = "the unique key `" + unique_key.first + "` is not exactly (char_id, place)";
			return false;
		}
	}

	return true;
}

void armory_wardrobe_init( void ){
	armory_wardrobe_ready = false;

	if( !armory_look_enabled() ){
		ShowWarning( "armory: the look collection is closed: the wardrobe is CLOSED for this run.\n" );
		return;
	}

	// Ce que la garde-robe lit et écrit, nommé colonne par colonne, et des
	// écritures qui ne posent aucune ligne : un schéma d'une autre forme ou un
	// droit manquant ferment la garde-robe, déblocage compris, au lieu de la
	// laisser s'annoncer ouverte.
	struct s_probe {
		const char* query;
		bool reads;
	};

	static const s_probe probes[] = {
		{ "SELECT `char_id`,`place`,`nameid` FROM `armory_look_worn` LIMIT 0", true },
		{ "INSERT INTO `armory_look_worn` (`char_id`,`place`,`nameid`) SELECT `char_id`,`place`,`nameid` FROM `armory_look_worn` WHERE 1=0 "
			"ON DUPLICATE KEY UPDATE `nameid` = VALUES(`nameid`)", false },
		{ "DELETE FROM `armory_look_worn` WHERE 1=0", false },
		{ "SELECT `bound_unique_id` FROM `armory_look` LIMIT 0", true },
		{ "INSERT INTO `armory_look` (`user_id`,`nameid`,`account_id`,`char_id`,`bound_unique_id`) "
			"SELECT `user_id`,`nameid`,`account_id`,`char_id`,`bound_unique_id` FROM `armory_look` WHERE 1=0", false },
		{ "UPDATE `armory_piece` SET `bound` = `bound` WHERE 1=0", false },
	};

	for( const s_probe& probe : probes ){
		if( Sql_QueryStr( mmysql_handle, probe.query ) != SQL_SUCCESS ){
			const uint32 code = Sql_GetError( mmysql_handle );

			Sql_ShowDebug( mmysql_handle );
			ShowError( "armory: the wardrobe tables are not those of sql-files/armory_wardrobe.sql, or cannot be written (error %u): the wardrobe is CLOSED for this run.\n", code );
			return;
		}

		if( probe.reads ){
			Sql_FreeResult( mmysql_handle );
		}
	}

	std::string why;

	if( !armory_wardrobe_key_holds( why ) ){
		ShowError( "armory: the table `armory_look_worn` is not the one of sql-files/armory_wardrobe.sql (%s): the wardrobe is CLOSED for this run.\n", why.c_str() );
		return;
	}

	armory_wardrobe_ready = true;
}

bool armory_wardrobe_slot_of( uint32 place, e_armory_wardrobe_slot& slot ){
	for( uint8 i = 0; i < ARMORY_WARDROBE_SLOTS; i++ ){
		if( ARMORY_WARDROBE_SLOT_DEFS[i].place == place ){
			slot = static_cast<e_armory_wardrobe_slot>( i );
			return true;
		}
	}

	return false;
}

bool armory_wardrobe_fits( const s_armory_look& look, e_armory_wardrobe_slot slot ){
	// Un look sans sprite n'a rien à montrer.
	if( look.look == 0 || slot >= ARMORY_WARDROBE_SLOTS ){
		return false;
	}

	if( slot == ARMORY_WARDROBE_GARMENT ){
		return look.garment;
	}

	return !look.garment && ( look.head_floors & ARMORY_WARDROBE_SLOT_DEFS[slot].floor ) != 0;
}

bool armory_wardrobe_job_allows( const map_session_data* sd, const s_armory_look& look ){
	for( const t_itemid nameid : look.items ){
		const std::shared_ptr<item_data> idata = item_db.find( nameid );

		if( idata != nullptr && pc_job_can_wear( sd, idata.get() ) ){
			return true;
		}
	}

	return false;
}

/// Le look du catalogue que ce représentant désigne ; nullptr s'il n'en est plus.
static const s_armory_look* armory_wardrobe_look_of( t_itemid nameid ){
	uint32 rank;

	if( nameid == 0 || !armory_look_find( nameid, rank ) ){
		return nullptr;
	}

	return &armory_look_catalog()[rank];
}

/// La vue que le styliste pose à cet étage ; 0 sans transmog, et pour la cape.
static int64 armory_wardrobe_transmog( map_session_data* sd, e_armory_wardrobe_slot slot ){
	static int32 variables[ARMORY_WARDROBE_SLOTS] = {};
	const char* name = ARMORY_WARDROBE_SLOT_DEFS[slot].transmog;

	if( name == nullptr ){
		return 0;
	}

	if( variables[slot] == 0 ){
		variables[slot] = add_str( name );
	}

	const int64 view = pc_readglobalreg( sd, variables[slot] );

	return view > 0 ? view : 0;
}

/// La session sait-elle ce look débloqué ? Lit ce qu'elle a chargé.
static bool armory_wardrobe_unlocked( const map_session_data* sd, uint32 rank ){
	for( const t_itemid known : sd->armory_looks ){
		uint32 known_rank;

		if( armory_look_find( known, known_rank ) && known_rank == rank ){
			return true;
		}
	}

	return false;
}

void armory_wardrobe_load( map_session_data* sd ){
	nullpo_retv( sd );

	sd->armory_wardrobe_worn.fill( 0 );
	sd->armory_wardrobe_send_due = true;

	// Sans compte Moonlight, aucun look n'est acquis : rien ne se porte.
	if( !armory_wardrobe_enabled() || sd->status.char_id == 0 || sd->status.user_id == 0 ){
		return;
	}

	if( Sql_Query( mmysql_handle, "SELECT `place`,`nameid` FROM `armory_look_worn` WHERE `char_id` = '%u'", sd->status.char_id ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return;
	}

	while( Sql_NextRow( mmysql_handle ) == SQL_SUCCESS ){
		char* place_data = nullptr;
		char* nameid_data = nullptr;

		if( Sql_GetData( mmysql_handle, 0, &place_data, nullptr ) != SQL_SUCCESS || place_data == nullptr ||
			Sql_GetData( mmysql_handle, 1, &nameid_data, nullptr ) != SQL_SUCCESS || nameid_data == nullptr ){
			continue;
		}

		e_armory_wardrobe_slot slot;
		uint32 rank;
		const t_itemid nameid = static_cast<t_itemid>( strtoul( nameid_data, nullptr, 10 ) );

		// Une ligne dont le look a quitté l'album, que le compte ne sait plus
		// débloqué, ou qui ne se porte plus à sa place, reste en base sans se
		// montrer.
		if( !armory_wardrobe_slot_of( static_cast<uint32>( strtoul( place_data, nullptr, 10 ) ), slot ) || nameid == 0 || !armory_look_find( nameid, rank ) ||
			!armory_wardrobe_unlocked( sd, rank ) || !armory_wardrobe_fits( armory_look_catalog()[rank], slot ) ){
			continue;
		}

		sd->armory_wardrobe_worn[slot] = armory_look_catalog()[rank].nameid;
	}

	Sql_FreeResult( mmysql_handle );

	// Une seule vérité par place : le transmog, posé après le look, l'emporte,
	// et la ligne du look s'efface.
	for( uint8 i = 0; i < ARMORY_WARDROBE_SLOTS; i++ ){
		const e_armory_wardrobe_slot slot = static_cast<e_armory_wardrobe_slot>( i );

		if( sd->armory_wardrobe_worn[slot] != 0 && armory_wardrobe_transmog( sd, slot ) != 0 ){
			sd->armory_wardrobe_worn[slot] = 0;

			if( Sql_Query( mmysql_handle, "DELETE FROM `armory_look_worn` WHERE `char_id` = '%u' AND `place` = '%u'", sd->status.char_id,
					static_cast<uint32>( ARMORY_WARDROBE_SLOT_DEFS[slot].place ) ) != SQL_SUCCESS ){
				Sql_ShowDebug( mmysql_handle );
			}
		}
	}
}

/// La vue que la place affiche.
static int16& armory_wardrobe_view( map_session_data* sd, e_armory_wardrobe_slot slot ){
	switch( slot ){
		case ARMORY_WARDROBE_LOW:
			return sd->status.head_bottom;
		case ARMORY_WARDROBE_GARMENT:
			return sd->status.robe;
		case ARMORY_WARDROBE_TOP:
			return sd->status.head_top;
		default:
			return sd->status.head_mid;
	}
}

/// Le look de cette place se montre-t-il, ou le job le retient-il ?
static bool armory_wardrobe_shows( const map_session_data* sd, const s_armory_look& look, e_armory_wardrobe_slot slot ){
	return armory_wardrobe_fits( look, slot ) && armory_wardrobe_job_allows( sd, look );
}

void armory_wardrobe_apply_view( map_session_data* sd, bool costumes_shown ){
	nullpo_retv( sd );

	for( uint8 i = 0; i < ARMORY_WARDROBE_SLOTS; i++ ){
		const e_armory_wardrobe_slot slot = static_cast<e_armory_wardrobe_slot>( i );
		const s_armory_look* look = costumes_shown ? armory_wardrobe_look_of( sd->armory_wardrobe_worn[slot] ) : nullptr;

		sd->armory_wardrobe_shown[slot] = 0;

		if( look == nullptr || !armory_wardrobe_shows( sd, *look, slot ) || armory_wardrobe_transmog( sd, slot ) != 0 ){
			continue;
		}

		armory_wardrobe_view( sd, slot ) = static_cast<int16>( look->look );
		sd->armory_wardrobe_shown[slot] = look->nameid;
	}
}

/// Les statuts que le script d'équipement de chaque objet pose, lus une fois
/// par objet et vidés quand la base d'objets se recharge.
static std::unordered_map<t_itemid, std::vector<int32>> armory_wardrobe_status_cache;

void armory_wardrobe_item_db_reloaded( void ){
	armory_wardrobe_status_cache.clear();
	hat_effects_of_items_reset();
}

/// Les statuts d'affichage que le script d'équipement d'un objet pose
/// (`sc_start SC_…`), lus une fois par objet.
static const std::vector<int32>& armory_wardrobe_statuses_of( t_itemid nameid ){
	std::unordered_map<t_itemid, std::vector<int32>>& cache = armory_wardrobe_status_cache;

	const auto found = cache.find( nameid );

	if( found != cache.end() ){
		return found->second;
	}

	std::vector<int32>& statuses = cache[nameid];
	const std::shared_ptr<item_data> idata = item_db.find( nameid );

	if( idata == nullptr ){
		return statuses;
	}

	const std::string& src = idata->equip_script_src;
	const auto is_ident = []( char c ){
		return ( c >= '0' && c <= '9' ) || ( c >= 'A' && c <= 'Z' ) || ( c >= 'a' && c <= 'z' ) || c == '_';
	};

	for( size_t at = src.find( "sc_start" ); at != std::string::npos; at = src.find( "sc_start", at + 1 ) ){
		// Le statut que nomme CETTE instruction : rien au-delà de son `;`.
		const size_t statement_end = std::min( src.find( ';', at ), src.size() );
		const size_t name = src.find( "SC_", at );

		if( name == std::string::npos || name >= statement_end ){
			continue;
		}

		size_t end = name;

		while( end < src.size() && is_ident( src[end] ) ){
			end++;
		}

		int64 value = 0;

		if( script_get_constant( src.substr( name, end - name ).c_str(), &value ) && value > SC_NONE && value < SC_MAX &&
			std::find( statuses.begin(), statuses.end(), static_cast<int32>( value ) ) == statuses.end() ){
			statuses.push_back( static_cast<int32>( value ) );
		}
	}

	return statuses;
}

/// Les effets de chapeau du script d'un objet.
static const std::vector<int16>& armory_wardrobe_effects_of( t_itemid nameid ){
	static const std::vector<int16> none;
	const auto& of_items = hat_effects_of_items();
	const auto found = of_items.find( nameid );

	return found != of_items.end() ? found->second : none;
}

/// Un objet que le personnage porte nomme-t-il cet effet, ou ce statut ?
static bool armory_wardrobe_item_wants( const map_session_data* sd, int16 effect, int32 status ){
	for( int32 eqi = 0; eqi < EQI_MAX; eqi++ ){
		const int16 idx = sd->equip_index[eqi];

		if( idx < 0 || idx >= MAX_INVENTORY || sd->inventory_data[idx] == nullptr ){
			continue;
		}

		const t_itemid nameid = sd->inventory.u.items_inventory[idx].nameid;
		const std::vector<int16>& effects = armory_wardrobe_effects_of( nameid );
		const std::vector<int32>& statuses = armory_wardrobe_statuses_of( nameid );

		if( ( effect != 0 && std::find( effects.begin(), effects.end(), effect ) != effects.end() ) ||
			( status != 0 && std::find( statuses.begin(), statuses.end(), status ) != statuses.end() ) ){
			return true;
		}
	}

	return false;
}

/**
 * Les effets de chapeau et les statuts d'affichage suivent les looks montrés.
 * La garde-robe ne retire que ce qu'elle a posé elle-même, et le garde quand un
 * objet porté le nomme aussi : son script le reposerait, et son retrait l'ôtera.
 * @return vrai si un effet de chapeau a paru ou s'en est allé
 */
static bool armory_wardrobe_sync_effects( map_session_data* sd ){
	std::vector<int16> effects;
	std::vector<int32> statuses;

	for( uint8 i = 0; i < ARMORY_WARDROBE_SLOTS; i++ ){
		const t_itemid nameid = sd->armory_wardrobe_shown[i];

		if( nameid == 0 ){
			continue;
		}

		for( const int16 effect : armory_wardrobe_effects_of( nameid ) ){
			if( std::find( effects.begin(), effects.end(), effect ) == effects.end() ){
				effects.push_back( effect );
			}
		}

		for( const int32 status : armory_wardrobe_statuses_of( nameid ) ){
			if( std::find( statuses.begin(), statuses.end(), status ) == statuses.end() ){
				statuses.push_back( status );
			}
		}
	}

	std::vector<int16>& worn = sd->ud.hatEffects;
	const bool announce = !sd->state.connect_new;
	bool changed = false;

	for( const int16 effect : std::vector<int16>( sd->armory_wardrobe_effects ) ){
		if( std::find( effects.begin(), effects.end(), effect ) != effects.end() ){
			continue;
		}

		rathena::util::vector_erase_if_exists( sd->armory_wardrobe_effects, effect );

		if( !armory_wardrobe_item_wants( sd, effect, 0 ) && rathena::util::vector_erase_if_exists( worn, effect ) ){
			changed = true;

			if( announce ){
				clif_hat_effect_single( *sd, static_cast<uint16>( effect ), false );
			}
		}
	}

	for( const int16 effect : effects ){
		if( rathena::util::vector_exists( worn, effect ) ){
			continue;
		}

		worn.push_back( effect );
		sd->armory_wardrobe_effects.push_back( effect );
		changed = true;

		if( announce ){
			clif_hat_effect_single( *sd, static_cast<uint16>( effect ), true );
		}
	}

	for( const int32 status : std::vector<int32>( sd->armory_wardrobe_statuses ) ){
		if( std::find( statuses.begin(), statuses.end(), status ) != statuses.end() ){
			continue;
		}

		rathena::util::vector_erase_if_exists( sd->armory_wardrobe_statuses, status );

		if( !armory_wardrobe_item_wants( sd, 0, status ) && sd->sc.getSCE( static_cast<sc_type>( status ) ) != nullptr ){
			status_change_end( sd, static_cast<sc_type>( status ) );
		}
	}

	for( const int32 status : statuses ){
		if( sd->sc.getSCE( static_cast<sc_type>( status ) ) != nullptr ){
			continue;
		}

		sc_start( sd, sd, static_cast<sc_type>( status ), 100, 0, INFINITE_TICK );

		if( sd->sc.getSCE( static_cast<sc_type>( status ) ) != nullptr && !rathena::util::vector_exists( sd->armory_wardrobe_statuses, status ) ){
			sd->armory_wardrobe_statuses.push_back( status );
		}
	}

	sd->armory_wardrobe_synced = sd->armory_wardrobe_shown;
	sd->armory_wardrobe_dirty = false;

	return changed;
}

void armory_wardrobe_state( map_session_data* sd, std::vector<s_armory_worn_place>& places ){
	places.clear();

	for( uint8 i = 0; i < ARMORY_WARDROBE_SLOTS; i++ ){
		const e_armory_wardrobe_slot slot = static_cast<e_armory_wardrobe_slot>( i );
		const s_armory_wardrobe_slot_def& def = ARMORY_WARDROBE_SLOT_DEFS[slot];
		const int64 transmog = armory_wardrobe_transmog( sd, slot );
		// Le transmog l'emporte : une place n'a jamais les deux.
		const t_itemid nameid = transmog != 0 ? 0 : sd->armory_wardrobe_worn[slot];

		if( nameid == 0 && transmog == 0 ){
			continue;
		}

		const s_armory_look* look = armory_wardrobe_look_of( nameid );

		places.push_back( { static_cast<uint8>( def.place ), nameid, static_cast<uint32>( transmog ),
			look != nullptr && !armory_wardrobe_job_allows( sd, *look ) } );
	}
}

/// L'état porté part au client qui lit la garde-robe, s'il a changé depuis son
/// dernier envoi. Il ne se bâtit que si un geste l'a pu changer, ou le job et
/// le groupe dont dépend HIDDEN_JOB : la vue se recalcule à chaque unité qui
/// entre ou sort de la vue du personnage.
static void armory_wardrobe_send( map_session_data* sd ){
	if( !sd->state.armory_wardrobe_known ){
		return;
	}

	if( !sd->armory_wardrobe_send_due && sd->armory_wardrobe_sent_valid && sd->armory_wardrobe_sent_class == sd->status.class_ &&
		sd->armory_wardrobe_sent_group == sd->group_id ){
		return;
	}

	sd->armory_wardrobe_send_due = false;
	sd->armory_wardrobe_sent_class = sd->status.class_;
	sd->armory_wardrobe_sent_group = sd->group_id;

	std::vector<s_armory_worn_place> places;

	armory_wardrobe_state( sd, places );

	if( sd->armory_wardrobe_sent_valid && places == sd->armory_wardrobe_sent ){
		return;
	}

	clif_moonclient_armory_look_worn( *sd, places );
	sd->armory_wardrobe_sent.swap( places );
	sd->armory_wardrobe_sent_valid = true;
}

void armory_wardrobe_view_changed( map_session_data* sd ){
	nullpo_retv( sd );

	if( !armory_wardrobe_enabled() ){
		return;
	}

	// La vue se recalcule souvent (chaque unité qui entre en vue) : les effets
	// ne se rejugent que si ce qui se montre a changé.
	if( sd->armory_wardrobe_dirty || sd->armory_wardrobe_shown != sd->armory_wardrobe_synced ){
		armory_wardrobe_sync_effects( sd );
	}

	armory_wardrobe_send( sd );
}

void armory_wardrobe_unequipped( map_session_data* sd ){
	nullpo_retv( sd );

	if( !armory_wardrobe_enabled() ){
		return;
	}

	sd->armory_wardrobe_dirty = true;

	if( armory_wardrobe_sync_effects( sd ) && !sd->state.connect_new ){
		style_layers_look_changed( *sd );
	}
}

void armory_wardrobe_announced( map_session_data* sd ){
	nullpo_retv( sd );

	sd->state.armory_wardrobe_known = 1;
	sd->armory_wardrobe_sent_valid = false;
	armory_wardrobe_send( sd );
}

e_armory_result armory_wardrobe_guard( const map_session_data* sd ){
	nullpo_retr( ARMORY_FAIL, sd );

	if( !armory_wardrobe_enabled() || !armory_gestures_open() ){
		return ARMORY_UNAVAILABLE;
	}

	if( sd->status.user_id == 0 ){
		return ARMORY_NO_ACCOUNT;
	}

	if( !armory_is_open( sd ) ){
		return ARMORY_NOT_OPEN;
	}

	// Une session qui n'a pas annoncé la garde-robe ne lirait pas son état.
	if( !sd->state.armory_wardrobe_known ){
		return ARMORY_FAIL;
	}

	return ARMORY_OK;
}

/// Le setlook que le styliste pose à cet étage.
static int16* armory_wardrobe_setlook( map_session_data* sd, e_armory_wardrobe_slot slot ){
	switch( slot ){
		case ARMORY_WARDROBE_LOW:
			return &sd->setlook_head_bottom;
		case ARMORY_WARDROBE_TOP:
			return &sd->setlook_head_top;
		case ARMORY_WARDROBE_MID:
			return &sd->setlook_head_mid;
		default:
			return nullptr;
	}
}

e_armory_result armory_wardrobe_wear( map_session_data* sd, uint32 place, t_itemid nameid, t_itemid& worn, bool& changed ){
	nullpo_retr( ARMORY_FAIL, sd );

	worn = 0;
	changed = false;

	if( const e_armory_result guard = armory_wardrobe_guard( sd ); guard != ARMORY_OK ){
		return guard;
	}

	e_armory_wardrobe_slot slot;

	if( !armory_wardrobe_slot_of( place, slot ) ){
		return ARMORY_BAD_PLACE;
	}

	uint32 rank;

	if( !armory_look_find( nameid, rank ) ){
		return ARMORY_LOOK_NOT_IN_ALBUM;
	}

	const s_armory_look& look = armory_look_catalog()[rank];

	worn = look.nameid;

	// Débloqué depuis un autre compte de jeu, il compte : la base se relit, et le
	// verdict annonce ce que la session ne savait pas.
	if( !armory_look_relearn( sd ) ){
		return ARMORY_FAIL;
	}

	if( !armory_wardrobe_unlocked( sd, rank ) ){
		return ARMORY_LOOK_NOT_ACQUIRED;
	}

	if( !armory_wardrobe_fits( look, slot ) ){
		return ARMORY_BAD_PLACE;
	}

	if( !armory_wardrobe_job_allows( sd, look ) ){
		return ARMORY_LOOK_JOB;
	}

	const bool transmogged = armory_wardrobe_transmog( sd, slot ) != 0;

	if( sd->armory_wardrobe_worn[slot] == look.nameid && !transmogged ){
		return ARMORY_OK;
	}

	if( sd->armory_wardrobe_worn[slot] != look.nameid ){
		if( Sql_Query( mmysql_handle, "INSERT INTO `armory_look_worn` (`char_id`,`place`,`nameid`) VALUES ('%u','%u','%u') "
				"ON DUPLICATE KEY UPDATE `nameid` = VALUES(`nameid`)", sd->status.char_id, static_cast<uint32>( place ), look.nameid ) != SQL_SUCCESS ){
			Sql_ShowDebug( mmysql_handle );
			return ARMORY_FAIL;
		}

		sd->armory_wardrobe_worn[slot] = look.nameid;
	}

	changed = true;
	sd->armory_wardrobe_send_due = true;

	// Une seule vérité par place : le look efface le transmog du styliste.
	if( transmogged ){
		pc_setglobalreg( sd, add_str( ARMORY_WARDROBE_SLOT_DEFS[slot].transmog ), 0 );
	}

	if( int16* setlook = armory_wardrobe_setlook( sd, slot ); setlook != nullptr ){
		*setlook = 0;
	}

	pc_set_costume_view( sd );

	return ARMORY_OK;
}

/// Retire la ligne d'une place, et la place de la session.
/// @param deleted reçoit vrai si une ligne a quitté la base
static bool armory_wardrobe_clear( map_session_data* sd, e_armory_wardrobe_slot slot, bool* deleted = nullptr ){
	if( Sql_Query( mmysql_handle, "DELETE FROM `armory_look_worn` WHERE `char_id` = '%u' AND `place` = '%u'", sd->status.char_id,
			static_cast<uint32>( ARMORY_WARDROBE_SLOT_DEFS[slot].place ) ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return false;
	}

	if( deleted != nullptr ){
		*deleted = Sql_NumRowsAffected( mmysql_handle ) > 0;
	}

	sd->armory_wardrobe_worn[slot] = 0;
	sd->armory_wardrobe_send_due = true;
	return true;
}

e_armory_result armory_wardrobe_remove( map_session_data* sd, uint32 place, bool& changed ){
	nullpo_retr( ARMORY_FAIL, sd );

	changed = false;

	if( const e_armory_result guard = armory_wardrobe_guard( sd ); guard != ARMORY_OK ){
		return guard;
	}

	e_armory_wardrobe_slot slot;

	if( !armory_wardrobe_slot_of( place, slot ) ){
		return ARMORY_BAD_PLACE;
	}

	const bool worn = sd->armory_wardrobe_worn[slot] != 0;
	bool deleted = false;

	// La ligne part même si la session ne la montrait pas : un look sorti de
	// l'album, ou que le compte ne sait plus, ne reste pas en base.
	if( !armory_wardrobe_clear( sd, slot, &deleted ) ){
		return ARMORY_FAIL;
	}

	if( worn || deleted ){
		changed = true;
		// L'état porté repart, même inchangé : le retrait d'une ligne le suit.
		sd->armory_wardrobe_sent_valid = false;
		pc_set_costume_view( sd );
	}

	return ARMORY_OK;
}

bool armory_wardrobe_transmog_changed( map_session_data* sd, int32 equip_index ){
	nullpo_retr( false, sd );

	for( uint8 i = 0; i < ARMORY_WARDROBE_SLOTS; i++ ){
		const s_armory_wardrobe_slot_def& def = ARMORY_WARDROBE_SLOT_DEFS[i];

		if( def.equip_index != equip_index || def.transmog == nullptr ){
			continue;
		}

		const e_armory_wardrobe_slot slot = static_cast<e_armory_wardrobe_slot>( i );

		if( pc_readglobalreg( sd, add_str( def.transmog ) ) > 0 ){
			// Une seule vérité par place : le transmog posé efface le look. Une
			// ligne qui ne s'efface pas cède au transmog au prochain chargement.
			if( armory_wardrobe_enabled() && sd->armory_wardrobe_worn[slot] != 0 && !armory_wardrobe_clear( sd, slot ) ){
				sd->armory_wardrobe_worn[slot] = 0;
			}
		}else if( int16* setlook = armory_wardrobe_setlook( sd, slot ); setlook != nullptr ){
			// Sans transmog, l'étage montre ce que la vue calcule : l'équipement,
			// le costume ou le look. Le `setlook` que le styliste pose en
			// remettant l'étage à zéro les cacherait jusqu'à la reconnexion.
			*setlook = 0;
		}

		sd->armory_wardrobe_send_due = true;
		pc_set_costume_view( sd );
		return true;
	}

	return false;
}
