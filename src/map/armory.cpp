// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "armory.hpp"

#include <algorithm> // std::find, std::min, std::transform
#include <cctype> // std::tolower
#include <cstdlib> // strtoul, strtoull
#include <cstring> // memcpy, strnlen
#include <ctime> // time : la borne du journal, par jour
#include <deque>
#include <map>
#include <set>
#include <tuple>
#include <unordered_map>
#include <unordered_set>

#include <common/nullpo.hpp>
#include <common/showmsg.hpp>
#include <common/sql.hpp>
#include <common/strlib.hpp> // StringBuf
#include <common/timer.hpp> // add_timer : le rattrapage des looks, par tranches

#include "achievement.hpp" // achievement_update_objective : les paliers de la collection de looks
#include "battle.hpp" // battle_config.armory_max_pieces, armory_max_costumes
#include "cashshop.hpp" // cash_shop_db : la boutique de votes, dont le catalogue des looks se tire
#include "chrif.hpp" // chrif_save : le sac suit l'armurerie en base
#include "clif.hpp" // clif_moonclient_armory_look_news : un look ouvert hors d'un geste de la session
#include "itemdb.hpp"
#include "log.hpp"
#include "map.hpp" // mmysql_handle
#include "pc.hpp"
#include "script.hpp" // PCBLOCK_EQUIP
#include "status.hpp" // SC_PYROCLASTIC
#include "storage.hpp" // storage_db : les tables des coffres de compte

// Le schéma nomme ses colonnes de cartes et d'options une à une.
static_assert( MAX_SLOTS == 4, "armory_piece porte card0 a card3" );
static_assert( MAX_ITEM_RDM_OPT == 5, "armory_piece porte option_*0 a option_*4" );

/* ------------------------------------------------------------------------- *
 * Le verrou : un porteur par compte Moonlight
 * ------------------------------------------------------------------------- */

/// user_id -> account_id de la session qui tient l'armurerie. Une session y
/// figure exactement tant que son bit `state.armory_open` est posé.
static std::unordered_map<uint32, uint32> armory_holders;

static bool armory_look_refresh( map_session_data* sd, bool send );
static void armory_look_refresh_users( const std::unordered_set<uint32>& user_ids, const map_session_data* except = nullptr );
static void armory_look_open_settled( uint32 user_id, t_itemid nameid );
static TIMER_FUNC( armory_look_catchup_timer );

bool armory_is_open( const map_session_data* sd ){
	return sd != nullptr && sd->state.armory_open != 0;
}

/// Ce qui interdit de déplacer une pièce : un échange, une boutique de joueur
/// ou de PNJ, un troc, un PNJ, la banque, un storage ouvert, une interface qui
/// tient une case du sac (raffinage, enchantement, réforme, un courrier en
/// cours d'écriture), un statut qui fige le personnage. Deux conteneurs
/// pourraient ne pas s'accorder sur qui tient la pièce, ou une interface garder
/// la case d'une pièce partie.
static bool armory_is_busy( map_session_data* sd ){
	return pc_istrading2( sd ) || pc_cant_act2( sd ) || sd->state.mail_writing;
}

/// Ce qui interdit de changer d'équipement, comme à qui enfile ou retire une
/// pièce à la main : la mort, un PNJ ou un script qui bloque l'équipement, un
/// statut qui fige.
static bool armory_equip_locked( map_session_data* sd ){
	return pc_isdead( sd ) || ( sd->npc_id != 0 && !sd->npc_item_flag ) ||
		( sd->state.block_action & PCBLOCK_EQUIP ) != 0 || sd->sc.opt1 != 0;
}

/// La pièce PORTÉE de cette place du sac est-elle retenue sur le personnage ?
/// S'ajoutent les statuts qui interdisent de retirer son équipement, et celui
/// qui interdit de changer d'arme.
static bool armory_unequip_locked( map_session_data* sd, int16 inv_index ){
	if( armory_equip_locked( sd ) ){
		return true;
	}

	if( sd->sc.empty() ){
		return false;
	}

	const struct item_data* id = sd->inventory_data[inv_index];

	return sd->sc.cant.unequip || ( sd->sc.getSCE( SC_PYROCLASTIC ) != nullptr && id != nullptr && id->type == IT_WEAPON );
}

/// Ce qui interdit d'enfiler un set : enfiler une pièce en retire une autre,
/// donc tout ce qui interdit l'un ou l'autre, et le délai qui suit un
/// changement d'équipement.
static bool armory_wear_locked( map_session_data* sd ){
	return armory_equip_locked( sd ) || DIFF_TICK( sd->canequip_tick, gettick() ) > 0 ||
		( !sd->sc.empty() && ( sd->sc.cant.equip || sd->sc.cant.unequip ) );
}

/// La table de l'armurerie n'existe pas : l'armurerie est fermée pour la séance.
static bool armory_disabled = false;
/// Le schéma des gestes est incomplet (armory_schema_holds) : aucun geste ne
/// s'ouvre pour la séance, mais les transits laissés en plan se résolvent.
static bool armory_gestures_closed = false;

e_armory_result armory_open( map_session_data* sd ){
	nullpo_retr( ARMORY_FAIL, sd );

	if( armory_disabled || armory_gestures_closed ){
		return ARMORY_UNAVAILABLE;
	}

	if( sd->status.user_id == 0 ){
		return ARMORY_NO_ACCOUNT;
	}

	if( armory_is_open( sd ) ){
		return ARMORY_OK;
	}

	if( armory_is_busy( sd ) ){
		return ARMORY_BUSY;
	}

	// Comme le storage : un groupe qui ne peut pas donner d'objets n'en range pas.
	if( !pc_can_give_items( sd ) ){
		return ARMORY_NO_PERMISSION;
	}

	auto it = armory_holders.find( sd->status.user_id );

	if( it != armory_holders.end() && it->second != sd->status.account_id ){
		map_session_data* holder = map_id2sd( it->second );

		// Le porteur doit être en ligne, tenir encore le verrou, appartenir
		// toujours à ce compte Moonlight ET avoir un client : un vendeur en
		// autotrade ne pourrait plus la fermer. Sinon l'entrée est périmée, et
		// elle se remplace.
		if( holder != nullptr && armory_is_open( holder ) && holder->status.user_id == sd->status.user_id && !holder->state.autotrade ){
			ShowInfo( "armory_open: user %u refused to account %u, held by account %u.\n",
				sd->status.user_id, sd->status.account_id, it->second );
			return ARMORY_IN_USE;
		}

		ShowWarning( "armory_open: stale lock of user %u (account %u) taken over by account %u.\n",
			sd->status.user_id, it->second, sd->status.account_id );
	}

	armory_holders[sd->status.user_id] = sd->status.account_id;
	sd->state.armory_open = 1;

	// Un autre compte de jeu du compte Moonlight a pu ouvrir des looks depuis
	// que la session a lu les siens. Elle les relit en prenant le verrou : tant
	// qu'elle le tient, personne d'autre n'en ouvre, et ce qu'elle sait est vrai.
	// Si son compteur grandit, les autres sessions du compte relisent aussi :
	// une ligne dont la session a perdu la réponse n'a été dite à personne.
	if( armory_look_refresh( sd, false ) ){
		armory_look_refresh_users( { sd->status.user_id }, sd );
	}

	return ARMORY_OK;
}

void armory_close( map_session_data* sd ){
	if( sd == nullptr || !armory_is_open( sd ) ){
		return;
	}

	sd->state.armory_open = 0;

	auto it = armory_holders.find( sd->status.user_id );

	if( it != armory_holders.end() && it->second == sd->status.account_id ){
		armory_holders.erase( it );
	}
}

static bool armory_settle_owed_undos( uint32 char_id, uint64 unique_id );

/// Les conditions de tout geste qui écrit.
static e_armory_result armory_gate( map_session_data* sd ){
	if( armory_disabled || armory_gestures_closed ){
		return ARMORY_UNAVAILABLE;
	}

	if( sd->status.user_id == 0 ){
		return ARMORY_NO_ACCOUNT;
	}

	if( !armory_is_open( sd ) ){
		return ARMORY_NOT_OPEN;
	}

	// Sans char-server, chrif_save() ne sauvegarde rien : la table serait
	// écrite et le sac non, et un arrêt du map-server dupliquerait un dépôt ou
	// perdrait un retrait.
	if( !chrif_isconnected() ){
		return ARMORY_UNAVAILABLE;
	}

	if( armory_is_busy( sd ) ){
		return ARMORY_BUSY;
	}

	// Une ligne qu'un dépôt échoué a laissée en transit se défait avant tout
	// autre geste. Tant qu'elle ne l'a pas pu, aucun geste ne s'écrit : un
	// nouveau dépôt de la même pièce réécrirait la ligne, que la défaite
	// rejouée ensuite rendrait « sortie » alors que la pièce a quitté le sac.
	if( !armory_settle_owed_undos( sd->status.char_id, 0 ) ){
		return ARMORY_UNAVAILABLE;
	}

	return ARMORY_OK;
}

/* ------------------------------------------------------------------------- *
 * Le journal
 * ------------------------------------------------------------------------- */

/// Les lignes qu'un envoi du journal porte au plus. Un geste de set en écrit
/// une quarantaine : seule une restitution par le staff en fait plusieurs envois.
static constexpr size_t ARMORY_LOG_ROWS_PER_QUERY = 200;
static constexpr uint8 ARMORY_LOG_NO_SLOT = 255;

static const char ARMORY_LOG_COLUMNS[] =
	"`action`,`cause`,`user_id`,`account_id`,`char_id`,`char_name`,`target_account_id`,`target_char_id`,"
	"`piece_no`,`unique_id`,`nameid`,`refine`,`enchantgrade`,`card0`,`card1`,`card2`,`card3`,"
	"`option_id0`,`option_val0`,`option_parm0`,`option_id1`,`option_val1`,`option_parm1`,"
	"`option_id2`,`option_val2`,`option_parm2`,`option_id3`,`option_val3`,`option_parm3`,"
	"`option_id4`,`option_val4`,`option_parm4`,"
	"`set_no`,`set_name`,`set_name_was`,`slot`,`detail`,`amount`,`amount_left`";

/// Les lignes du geste en cours, et ce que ses pièces héritent de lui.
static struct {
	std::vector<std::string> rows; ///< un n-uplet de VALUES par ligne
	int32 depth = 0;               ///< les gestes ouverts : seul le dernier fermé envoie
	uint8 cause = 0;               ///< le geste d'ensemble qui déplace les pièces
	uint16 set_no = 0;
	char set_name[ARMORY_SET_NAME_LENGTH + 1] = "";
} armory_journal;

/// Une ligne à écrire. Ce qui n'est pas rempli vaut zéro.
struct s_armory_log_line {
	e_armory_log_action action;
	uint32 piece_no = 0;
	const struct item* item = nullptr;
	uint16 set_no = 0;                  ///< 0 : le set du geste en cours, s'il y en a un
	const char* set_name = nullptr;     ///< nullptr : celui du geste en cours
	const char* set_name_was = nullptr;
	uint8 slot = ARMORY_LOG_NO_SLOT;
	int32 detail = 0;
	uint32 amount = 0;
	uint32 amount_left = 0;
	uint32 user_id = 0;                 ///< l'armurerie touchée ; 0 : celle de l'auteur
	uint32 target_account_id = 0;
	uint32 target_char_id = 0;
	bool first = false;                 ///< en tête des lignes du geste : son en-tête

	explicit s_armory_log_line( e_armory_log_action action_ ) : action( action_ ){}
};

/// Envoie les lignes en attente. Un échec se dit à la console et s'arrête là :
/// le mouvement a eu lieu, le journal ne le défait pas.
static void armory_log_flush(){
	armory_journal.cause = 0;
	armory_journal.set_no = 0;
	armory_journal.set_name[0] = '\0';

	std::vector<std::string> rows;

	rows.swap( armory_journal.rows );

	for( size_t first = 0; first < rows.size(); first += ARMORY_LOG_ROWS_PER_QUERY ){
		const size_t count = std::min( ARMORY_LOG_ROWS_PER_QUERY, rows.size() - first );
		std::string query = "INSERT INTO `armory_log` (";

		query += ARMORY_LOG_COLUMNS;
		query += ") VALUES ";

		for( size_t i = 0; i < count; i++ ){
			if( i != 0 ){
				query += ',';
			}

			query += rows[first + i];
		}

		if( Sql_QueryStr( mmysql_handle, query.c_str() ) != SQL_SUCCESS ){
			Sql_ShowDebug( mmysql_handle );
			ShowError( "armory_log: %d line(s) of the journal could not be written. The movements took place; nothing is undone.\n", static_cast<int32>( count ) );
		}
	}
}

static void armory_transit_commit();
static void armory_look_commit();

/// Tient un geste ouvert : ses lignes partent quand le dernier geste ouvert se
/// ferme. Un geste de set qui range ou reprend ses pièces une à une les écrit
/// ainsi toutes d'une requête. Les transits qu'il a posés sans les lier à une
/// sauvegarde attendent alors la prochaine. Les looks que ses dépôts ouvrent
/// s'écrivent juste avant, pour que leurs lignes partent avec les siennes.
class c_armory_log_scope {
public:
	c_armory_log_scope(){
		armory_journal.depth++;
	}

	~c_armory_log_scope(){
		if( armory_journal.depth == 1 ){
			armory_look_commit();
		}

		if( --armory_journal.depth == 0 ){
			armory_log_flush();
			armory_transit_commit();
		}
	}

	c_armory_log_scope( const c_armory_log_scope& ) = delete;
	c_armory_log_scope& operator=( const c_armory_log_scope& ) = delete;
};

/// Le geste d'ensemble en cours : les pièces qu'il déplace le nomment.
static void armory_log_context( e_armory_log_action cause, uint16 set_no = 0, const char* set_name = nullptr ){
	armory_journal.cause = static_cast<uint8>( cause );
	armory_journal.set_no = set_no;
	safestrncpy( armory_journal.set_name, set_name != nullptr ? set_name : "", sizeof( armory_journal.set_name ) );
}

/// Les lignes qu'un compte Moonlight écrit au plus, par jour, pour les gestes
/// qui ne déplacent rien : l'étoile, la marque ou le verrou, le rang et le nom
/// d'un set. Un client peut les répéter à pleine cadence ; le journal des
/// mouvements, lui, n'est jamais borné.
static constexpr uint32 ARMORY_LOG_UNMOVING_PER_DAY = 500;
static constexpr time_t ARMORY_SECONDS_PER_DAY = 24 * 60 * 60;

/// Cette ligne s'écrit-elle ? Faux pour un geste sans mouvement au-delà de la
/// borne du jour de son compte Moonlight. Le compte vit en mémoire : il repart
/// de zéro chaque jour et à chaque démarrage.
static bool armory_log_within_bound( e_armory_log_action action, uint32 user_id ){
	switch( action ){
		case ARMORY_LOG_FAVORITE:
		case ARMORY_LOG_SET_STYLE:
		case ARMORY_LOG_SET_MOVE:
		case ARMORY_LOG_SET_RENAME:
			break;
		default:
			return true;
	}

	static time_t counted_day = 0;
	static std::unordered_map<uint32, uint32> written;
	const time_t day = time( nullptr ) / ARMORY_SECONDS_PER_DAY;

	if( day != counted_day ){
		counted_day = day;
		written.clear();
	}

	uint32& count = written[user_id];

	if( count >= ARMORY_LOG_UNMOVING_PER_DAY ){
		return false;
	}

	if( ++count == ARMORY_LOG_UNMOVING_PER_DAY ){
		ShowWarning( "armory_log: user %u wrote %u lines of gestures that move nothing today; the next ones are not written until tomorrow.\n",
			user_id, ARMORY_LOG_UNMOVING_PER_DAY );
	}

	return true;
}

/// Met une ligne en attente. `sd` est qui agit.
static void armory_log_push( map_session_data* sd, const s_armory_log_line& line ){
	if( !armory_log_within_bound( line.action, line.user_id != 0 ? line.user_id : sd->status.user_id ) ){
		return;
	}

	static const struct item no_item = {};
	const struct item& it = line.item != nullptr ? *line.item : no_item;
	const uint16 set_no = line.set_no != 0 ? line.set_no : armory_journal.set_no;
	const char* set_name = line.set_name != nullptr ? line.set_name : ( set_no == armory_journal.set_no ? armory_journal.set_name : "" );
	const char* set_name_was = line.set_name_was != nullptr ? line.set_name_was : "";
	// L'en-tête d'un geste n'a pas d'autre cause que lui-même.
	const uint8 cause = static_cast<uint8>( line.action ) == armory_journal.cause ? 0 : armory_journal.cause;

	// Tout nom venu d'un joueur est échappé : celui du personnage, ceux du set.
	char char_name[NAME_LENGTH * 2 + 1];
	char escaped_set_name[ARMORY_SET_NAME_LENGTH * 2 + 1];
	char escaped_set_name_was[ARMORY_SET_NAME_LENGTH * 2 + 1];

	Sql_EscapeStringLen( mmysql_handle, char_name, sd->status.name, strnlen( sd->status.name, NAME_LENGTH ) );
	Sql_EscapeStringLen( mmysql_handle, escaped_set_name, set_name, strnlen( set_name, ARMORY_SET_NAME_LENGTH ) );
	Sql_EscapeStringLen( mmysql_handle, escaped_set_name_was, set_name_was, strnlen( set_name_was, ARMORY_SET_NAME_LENGTH ) );

	StringBuf buf;

	StringBuf_Init( &buf );
	StringBuf_Printf( &buf, "('%u','%u','%u','%u','%u','%s','%u','%u','%u','%" PRIu64 "','%u','%u','%u'",
		static_cast<uint32>( line.action ), static_cast<uint32>( cause ),
		line.user_id != 0 ? line.user_id : sd->status.user_id, sd->status.account_id, sd->status.char_id, char_name,
		line.target_account_id, line.target_char_id,
		line.piece_no, it.unique_id, it.nameid, static_cast<uint32>( static_cast<uint8>( it.refine ) ), static_cast<uint32>( it.enchantgrade ) );

	for( int32 i = 0; i < MAX_SLOTS; i++ ){
		StringBuf_Printf( &buf, ",'%u'", it.card[i] );
	}

	for( int32 i = 0; i < MAX_ITEM_RDM_OPT; i++ ){
		StringBuf_Printf( &buf, ",'%d','%d','%d'",
			static_cast<int32>( it.option[i].id ), static_cast<int32>( it.option[i].value ), static_cast<int32>( it.option[i].param ) );
	}

	StringBuf_Printf( &buf, ",'%u','%s','%s','%u','%d','%u','%u')",
		static_cast<uint32>( set_no ), escaped_set_name, escaped_set_name_was, static_cast<uint32>( line.slot ),
		line.detail, line.amount, line.amount_left );

	if( line.first ){
		armory_journal.rows.insert( armory_journal.rows.begin(), StringBuf_Value( &buf ) );
	}else{
		armory_journal.rows.emplace_back( StringBuf_Value( &buf ) );
	}

	// Hors de tout geste ouvert, la ligne part aussitôt.
	if( armory_journal.depth == 0 ){
		armory_log_flush();
	}
}

/// Une ligne qui ne porte qu'une pièce : son numéro et son objet.
static void armory_log_piece( map_session_data* sd, e_armory_log_action action, uint32 piece_no, const struct item& it, int32 detail = 0 ){
	s_armory_log_line line( action );

	line.piece_no = piece_no;
	line.item = &it;
	line.detail = detail;
	armory_log_push( sd, line );
}

/// Une pièce vient d'être rangée par un geste de `sd` : si c'est un costume, le
/// geste ouvrira son look en se fermant (armory_look_commit).
static void armory_look_note( map_session_data* sd, uint32 piece_no, const struct item& it );

/// Les anomalies déjà écrites pendant la séance : une anomalie que le joueur
/// peut provoquer à chaque geste ne s'écrit qu'une fois par pièce. Bornées :
/// au-delà, la liste repart de zéro et une anomalie se redit.
static std::set<std::tuple<uint64, uint32, uint32>> armory_noted;
static constexpr size_t ARMORY_NOTED_MAX = 4096;

/// Vrai la première fois que cette anomalie de cet exemplaire, sur cette
/// ligne, se présente pendant la séance.
static bool armory_note_once( e_armory_log_action action, uint64 unique_id, uint32 piece_no ){
	if( armory_noted.size() >= ARMORY_NOTED_MAX ){
		armory_noted.clear();
	}

	return armory_noted.insert( { unique_id, piece_no, static_cast<uint32>( action ) } ).second;
}

/// Cet objet porte l'identifiant d'une ligne À TRANCHER : ce n'est pas une
/// duplication qu'un geste découvre, c'est l'objet qui l'a fait laisser au
/// staff, ou la pièce dont le staff doit juger. Il n'entre pas — l'identifiant
/// est pris —, mais sans alerte : une ligne au journal, une fois.
static bool armory_note_held_twin( map_session_data* sd, const s_armory_piece& row, const struct item& it ){
	if( !armory_is_held( row.state ) ){
		return false;
	}

	if( armory_note_once( ARMORY_LOG_HELD_TWIN, it.unique_id, row.piece_no ) ){
		armory_log_piece( sd, ARMORY_LOG_HELD_TWIN, row.piece_no, it, static_cast<int32>( row.state ) );
	}

	return true;
}

void armory_log_stored_and_held( map_session_data* sd, const s_armory_piece& piece, e_armory_held held ){
	nullpo_retv( sd );

	if( armory_note_once( ARMORY_LOG_STORED_AND_HELD, piece.item.unique_id, piece.piece_no ) ){
		armory_log_piece( sd, ARMORY_LOG_STORED_AND_HELD, piece.piece_no, piece.item, static_cast<int32>( held ) );
	}
}

static const char* armory_log_action_name( uint32 action ){
	switch( action ){
		case ARMORY_LOG_DEPOSIT:           return "DEPOSIT";
		case ARMORY_LOG_WITHDRAW:          return "WITHDRAW";
		case ARMORY_LOG_RETURN_WAS:        return "RETURN_WAS";
		case ARMORY_LOG_ROW_DROPPED:       return "ROW_DROPPED";
		case ARMORY_LOG_REGISTERED:        return "REGISTERED";
		case ARMORY_LOG_DEPOSIT_UNWORN:    return "DEPOSIT_UNWORN";
		case ARMORY_LOG_LOOK:              return "LOOK";
		case ARMORY_LOG_FAVORITE:          return "FAVORITE";
		case ARMORY_LOG_STAFF_LOOKS:       return "STAFF_LOOKS";
		case ARMORY_LOG_SET_CREATE:        return "SET_CREATE";
		case ARMORY_LOG_SET_RENAME:        return "SET_RENAME";
		case ARMORY_LOG_SET_DELETE:        return "SET_DELETE";
		case ARMORY_LOG_SET_PLACE:         return "SET_PLACE";
		case ARMORY_LOG_SET_CLEAR:         return "SET_CLEAR";
		case ARMORY_LOG_SET_TAKE:          return "SET_TAKE";
		case ARMORY_LOG_SET_WEAR:          return "SET_WEAR";
		case ARMORY_LOG_SET_STORE:         return "SET_STORE";
		case ARMORY_LOG_SET_COPY:          return "SET_COPY";
		case ARMORY_LOG_DEPOSIT_MANY:      return "DEPOSIT_MANY";
		case ARMORY_LOG_WITHDRAW_MANY:     return "WITHDRAW_MANY";
		case ARMORY_LOG_SET_STYLE:         return "SET_STYLE";
		case ARMORY_LOG_SET_MOVE:          return "SET_MOVE";
		case ARMORY_LOG_STAFF_LIST:        return "STAFF_LIST";
		case ARMORY_LOG_STAFF_LOG:         return "STAFF_LOG";
		case ARMORY_LOG_STAFF_RESTORE:     return "STAFF_RESTORE";
		case ARMORY_LOG_STAFF_RESTORED:    return "STAFF_RESTORED";
		case ARMORY_LOG_STAFF_TRANSITS:    return "STAFF_TRANSITS";
		case ARMORY_LOG_STAFF_SETTLE:      return "STAFF_SETTLE";
		case ARMORY_LOG_DUPLICATE_DEPOSIT: return "DUPLICATE_DEPOSIT";
		case ARMORY_LOG_STORED_AND_HELD:   return "STORED_AND_HELD";
		case ARMORY_LOG_HELD_TWIN:         return "HELD_TWIN";
		case ARMORY_LOG_UNKNOWN_STATE:     return "UNKNOWN_STATE";
		case ARMORY_LOG_OUT_NOWHERE:       return "OUT_NOWHERE";
		case ARMORY_LOG_BOTH_PLACES:       return "BOTH_PLACES";
		case ARMORY_LOG_CHANGED_UNDER:     return "CHANGED_UNDER";
		case ARMORY_LOG_TRANSIT_TO_BAG:    return "TRANSIT_TO_BAG";
		case ARMORY_LOG_TRANSIT_TO_ARMORY: return "TRANSIT_TO_ARMORY";
		case ARMORY_LOG_TRANSIT_EARLY:     return "TRANSIT_EARLY";
		case ARMORY_LOG_TRANSIT_STUCK:     return "TRANSIT_STUCK";
	}

	return "?";
}

/* ------------------------------------------------------------------------- *
 * Les deux familles
 * ------------------------------------------------------------------------- */

bool armory_is_costume( const struct item_data* id ){
	return id != nullptr && id->type == IT_ARMOR && ( id->equip & EQP_COSTUME ) != 0;
}

e_armory_family armory_family_of( t_itemid nameid ){
	return armory_is_costume( item_db.find( nameid ).get() ) ? ARMORY_FAMILY_COSTUME : ARMORY_FAMILY_PIECE;
}

uint32 armory_family_max( e_armory_family family ){
	const int32 max = family == ARMORY_FAMILY_COSTUME ? battle_config.armory_max_costumes : battle_config.armory_max_pieces;

	return static_cast<uint32>( std::max( max, 0 ) );
}

e_armory_result armory_family_full( e_armory_family family ){
	return family == ARMORY_FAMILY_COSTUME ? ARMORY_COSTUMES_FULL : ARMORY_FULL;
}

/// Les lignes d'un compte Moonlight, par famille.
struct s_armory_counts {
	uint32 rows[ARMORY_FAMILY_COUNT] = {};

	/// `pending` lignes neuves de cette famille tiennent-elles sous son plafond ?
	bool fits( e_armory_family family, uint32 pending ) const {
		return rows[family] + pending <= armory_family_max( family );
	}
};

/// Le verdict d'un geste qui ferait entrer `pending` lignes neuves par
/// famille : ARMORY_OK si chacune tient sous son plafond, sinon celui de la
/// famille pleine, les pièces avant les costumes.
static e_armory_result armory_ceiling_verdict( const s_armory_counts& counts, const uint32 ( &pending )[ARMORY_FAMILY_COUNT] ){
	for( const e_armory_family family : { ARMORY_FAMILY_PIECE, ARMORY_FAMILY_COSTUME } ){
		if( pending[family] != 0 && !counts.fits( family, pending[family] ) ){
			return armory_family_full( family );
		}
	}

	return ARMORY_OK;
}

/* ------------------------------------------------------------------------- *
 * Lire et écrire une ligne
 * ------------------------------------------------------------------------- */

/// Les colonnes d'une ligne, dans l'ordre que lit armory_read_row().
static const char ARMORY_ROW_COLUMNS[] =
	"`piece_no`,`state`,`nameid`,`identify`,`refine`,`attribute`,"
	"`card0`,`card1`,`card2`,`card3`,"
	"`option_id0`,`option_val0`,`option_parm0`,`option_id1`,`option_val1`,`option_parm1`,"
	"`option_id2`,`option_val2`,`option_parm2`,`option_id3`,`option_val3`,`option_parm3`,"
	"`option_id4`,`option_val4`,`option_parm4`,"
	"`favorite`,`bound`,`unique_id`,`enchantgrade`,"
	"`stored_by_account`,`stored_by_char`,`holder_account`,`holder_char`,`costume`";
/// Leur nombre : six de tête, les cartes, les options, quatre de l'objet, quatre de qui, la famille.
static constexpr size_t ARMORY_ROW_COLUMN_COUNT = 6 + MAX_SLOTS + 3 * MAX_ITEM_RDM_OPT + 4 + 4 + 1;

/// Lit la ligne courante du résultat. Faux si une colonne manque.
/// @param with_holder_name une colonne de plus suit : le nom de qui la tient
/// @param first_column le rang de la première colonne de la ligne dans le résultat
static bool armory_read_row( s_armory_piece& piece, bool with_holder_name = false, size_t first_column = 0 ){
	size_t column = first_column;
	bool complete = true;

	auto next = [&]() -> const char* {
		char* data = nullptr;

		if( Sql_GetData( mmysql_handle, column++, &data, nullptr ) != SQL_SUCCESS || data == nullptr ){
			complete = false;
			return "0";
		}

		return data;
	};
	auto next_u32 = [&]() -> uint32 { return static_cast<uint32>( strtoul( next(), nullptr, 10 ) ); };
	auto next_int = [&]() -> int32 { return static_cast<int32>( strtol( next(), nullptr, 10 ) ); };

	piece = {};
	piece.piece_no = next_u32();
	switch( next_u32() ){
		case ARMORY_PIECE_STORED:   piece.state = ARMORY_PIECE_STORED; break;
		case ARMORY_PIECE_LEAVING:  piece.state = ARMORY_PIECE_LEAVING; break;
		case ARMORY_PIECE_ENTERING: piece.state = ARMORY_PIECE_ENTERING; break;
		case ARMORY_PIECE_HELD_LEAVING:  piece.state = ARMORY_PIECE_HELD_LEAVING; break;
		case ARMORY_PIECE_HELD_ENTERING: piece.state = ARMORY_PIECE_HELD_ENTERING; break;
		// Tout autre état vaut « sortie » : le seul qui ne vaut jamais objet.
		default:                    piece.state = ARMORY_PIECE_OUT; break;
	}

	piece.item.nameid = next_u32();
	piece.item.amount = 1;
	piece.item.identify = static_cast<char>( next_int() );
	piece.item.refine = static_cast<char>( next_u32() );
	piece.item.attribute = static_cast<char>( next_u32() );

	for( int32 i = 0; i < MAX_SLOTS; i++ ){
		piece.item.card[i] = next_u32();
	}

	for( int32 i = 0; i < MAX_ITEM_RDM_OPT; i++ ){
		piece.item.option[i].id = static_cast<int16>( next_int() );
		piece.item.option[i].value = static_cast<int16>( next_int() );
		piece.item.option[i].param = static_cast<char>( next_int() );
	}

	piece.item.favorite = static_cast<char>( next_u32() );
	piece.item.bound = static_cast<char>( next_u32() );
	piece.item.unique_id = strtoull( next(), nullptr, 10 );
	piece.item.enchantgrade = static_cast<uint8>( next_u32() );
	piece.stored_by_account = next_u32();
	piece.stored_by_char = next_u32();
	piece.holder_account = next_u32();
	piece.holder_char = next_u32();
	piece.family = next_u32() != 0 ? ARMORY_FAMILY_COSTUME : ARMORY_FAMILY_PIECE;

	if( with_holder_name ){
		safestrncpy( piece.holder_name, next(), sizeof( piece.holder_name ) );
	}

	return complete;
}

/// Ce qu'une lecture a rendu. « Aucune ligne » et « la base n'a pas répondu »
/// ne se confondent pas : la première est une réponse, la seconde une panne.
enum e_armory_read : uint8 {
	ARMORY_READ_FOUND,
	ARMORY_READ_NONE,
	ARMORY_READ_ERROR,
};

/// Lit UNE ligne du compte Moonlight, par la condition donnée.
/// @param cited reçoit, de la même lecture, si un set cite la pièce
static e_armory_read armory_select_one( uint32 user_id, const char* condition_column, uint64 value, s_armory_piece& piece, bool* cited = nullptr ){
	if( Sql_Query( mmysql_handle,
			"SELECT %s, EXISTS (SELECT 1 FROM `armory_set_slot` AS `s` WHERE `s`.`user_id` = `armory_piece`.`user_id` AND `s`.`piece_no` = `armory_piece`.`piece_no`) "
			"FROM `armory_piece` WHERE `user_id` = '%u' AND `%s` = '%" PRIu64 "'",
			ARMORY_ROW_COLUMNS, user_id, condition_column, value ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return ARMORY_READ_ERROR;
	}

	e_armory_read read;

	switch( Sql_NextRow( mmysql_handle ) ){
		case SQL_SUCCESS:
			read = armory_read_row( piece ) ? ARMORY_READ_FOUND : ARMORY_READ_ERROR;

			if( read == ARMORY_READ_FOUND && cited != nullptr ){
				char* data = nullptr;

				// La colonne qui suit celles de la ligne.
				if( Sql_GetData( mmysql_handle, ARMORY_ROW_COLUMN_COUNT, &data, nullptr ) != SQL_SUCCESS || data == nullptr ){
					read = ARMORY_READ_ERROR;
				}else{
					*cited = data[0] != '0';
				}
			}

			break;
		case SQL_NO_DATA:
			read = ARMORY_READ_NONE;
			break;
		default:
			Sql_ShowDebug( mmysql_handle );
			read = ARMORY_READ_ERROR;
			break;
	}

	Sql_FreeResult( mmysql_handle );

	return read;
}

/// Lit d'UNE requête les lignes du compte Moonlight qui portent ces numéros.
/// Un numéro sans ligne n'est pas dans `rows`. Faux si la base échoue.
static bool armory_select_many( uint32 user_id, const std::vector<uint32>& piece_nos, std::unordered_map<uint32, s_armory_piece>& rows ){
	rows.clear();

	if( piece_nos.empty() ){
		return true;
	}

	StringBuf buf;

	StringBuf_Init( &buf );
	StringBuf_Printf( &buf, "SELECT %s FROM `armory_piece` WHERE `user_id` = '%u' AND `piece_no` IN (", ARMORY_ROW_COLUMNS, user_id );

	for( size_t i = 0; i < piece_nos.size(); i++ ){
		StringBuf_Printf( &buf, "%s'%u'", i == 0 ? "" : ",", piece_nos[i] );
	}

	StringBuf_AppendStr( &buf, ")" );

	if( Sql_QueryStr( mmysql_handle, StringBuf_Value( &buf ) ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return false;
	}

	bool complete = true;
	int32 fetched;

	while( ( fetched = Sql_NextRow( mmysql_handle ) ) == SQL_SUCCESS ){
		s_armory_piece piece;

		if( !armory_read_row( piece ) ){
			complete = false;
			break;
		}

		rows[piece.piece_no] = piece;
	}

	if( fetched == SQL_ERROR ){
		Sql_ShowDebug( mmysql_handle );
		complete = false;
	}

	Sql_FreeResult( mmysql_handle );

	if( !complete ){
		rows.clear();
	}

	return complete;
}

/**
 * Ce que l'armurerie sait de ces exemplaires, d'UNE requête : combien de lignes
 * le compte Moonlight a dans chaque famille, et la ligne de chaque exemplaire
 * qui en a une.
 *
 * C'est la lecture d'avant un dépôt : elle dit si la pièce revient (ligne
 * sortie), si elle est un doublon (ligne rangée), si elle est neuve, et si le
 * plafond de sa famille laisse entrer une pièce neuve.
 */
static bool armory_lookup( uint32 user_id, const std::vector<uint64>& unique_ids, s_armory_counts& counts, std::unordered_map<uint64, s_armory_piece>& rows ){
	counts = {};
	rows.clear();

	StringBuf buf;

	StringBuf_Init( &buf );
	StringBuf_Printf( &buf,
		"SELECT `c`.`n_piece`, `c`.`n_costume`, %s FROM (SELECT COALESCE(SUM(`costume` = '%u'), 0) AS `n_piece`, COALESCE(SUM(`costume` = '%u'), 0) AS `n_costume` "
		"FROM `armory_piece` WHERE `user_id` = '%u') AS `c` "
		"LEFT JOIN `armory_piece` ON `armory_piece`.`user_id` = '%u' AND `armory_piece`.`unique_id` IN (",
		ARMORY_ROW_COLUMNS, static_cast<uint32>( ARMORY_FAMILY_PIECE ), static_cast<uint32>( ARMORY_FAMILY_COSTUME ), user_id, user_id );

	for( size_t i = 0; i < unique_ids.size(); i++ ){
		StringBuf_Printf( &buf, "%s'%" PRIu64 "'", i == 0 ? "" : ",", unique_ids[i] );
	}

	// Sans exemplaire à chercher, la jointure ne doit rien trouver.
	StringBuf_AppendStr( &buf, unique_ids.empty() ? "NULL)" : ")" );

	if( Sql_QueryStr( mmysql_handle, StringBuf_Value( &buf ) ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return false;
	}

	bool complete = false;
	int32 fetched;

	while( ( fetched = Sql_NextRow( mmysql_handle ) ) == SQL_SUCCESS ){
		char* piece_count_data = nullptr;
		char* costume_count_data = nullptr;
		char* piece_data = nullptr;

		if( Sql_GetData( mmysql_handle, 0, &piece_count_data, nullptr ) != SQL_SUCCESS || piece_count_data == nullptr ||
			Sql_GetData( mmysql_handle, 1, &costume_count_data, nullptr ) != SQL_SUCCESS || costume_count_data == nullptr ){
			complete = false;
			break;
		}

		counts.rows[ARMORY_FAMILY_PIECE] = static_cast<uint32>( strtoul( piece_count_data, nullptr, 10 ) );
		counts.rows[ARMORY_FAMILY_COSTUME] = static_cast<uint32>( strtoul( costume_count_data, nullptr, 10 ) );
		complete = true;

		// Aucune ligne de ces exemplaires : la jointure rend les comptes seuls.
		if( Sql_GetData( mmysql_handle, 2, &piece_data, nullptr ) != SQL_SUCCESS || piece_data == nullptr ){
			continue;
		}

		s_armory_piece piece;

		if( !armory_read_row( piece, false, 2 ) ){
			complete = false;
			break;
		}

		rows[piece.item.unique_id] = piece;
	}

	if( fetched == SQL_ERROR ){
		Sql_ShowDebug( mmysql_handle );
		complete = false;
	}

	Sql_FreeResult( mmysql_handle );

	if( !complete ){
		rows.clear();
	}

	return complete;
}

e_armory_held armory_find_held( const map_session_data* sd, uint64 unique_id ){
	nullpo_retr( ARMORY_HELD_NOWHERE, sd );

	if( unique_id == 0 ){
		return ARMORY_HELD_NOWHERE;
	}

	if( armory_find_in_bag( sd, unique_id ) >= 0 ){
		return ARMORY_HELD_BAG;
	}

	for( const struct item& it : sd->cart.u.items_cart ){
		if( it.nameid != 0 && it.amount > 0 && it.unique_id == unique_id ){
			return ARMORY_HELD_CART;
		}
	}

	// Un coffre qui n'est pas chargé est vide : il ne dit rien, à tort ou à raison.
	for( const struct s_account_storage* stor : { &sd->storage, &sd->premiumStorage } ){
		for( const struct item& it : stor->items ){
			if( it.nameid != 0 && it.amount > 0 && it.unique_id == unique_id ){
				return ARMORY_HELD_STORAGE;
			}
		}
	}

	return ARMORY_HELD_NOWHERE;
}

/// Deux objets sont-ils le même exemplaire dans le même état ? Tout ce qu'une
/// ligne porte, hors le favori, qui n'est qu'un réglage du sac.
static bool armory_same_item( const struct item& a, const struct item& b ){
	if( a.nameid != b.nameid || a.unique_id != b.unique_id || a.identify != b.identify || a.refine != b.refine ||
		a.attribute != b.attribute || a.bound != b.bound || a.enchantgrade != b.enchantgrade ){
		return false;
	}

	for( int32 i = 0; i < MAX_SLOTS; i++ ){
		if( a.card[i] != b.card[i] ){
			return false;
		}
	}

	for( int32 i = 0; i < MAX_ITEM_RDM_OPT; i++ ){
		if( a.option[i].id != b.option[i].id || a.option[i].value != b.option[i].value || a.option[i].param != b.option[i].param ){
			return false;
		}
	}

	return true;
}

int16 armory_find_in_bag( const map_session_data* sd, uint64 unique_id ){
	nullpo_retr( -1, sd );

	if( unique_id == 0 ){
		return -1;
	}

	for( int16 i = 0; i < MAX_INVENTORY; i++ ){
		const struct item& it = sd->inventory.u.items_inventory[i];

		if( it.nameid != 0 && it.amount > 0 && it.unique_id == unique_id ){
			return i;
		}
	}

	return -1;
}

/// « col = valeur » pour chaque champ de l'objet qu'une ligne porte, hors
/// `nameid` et `unique_id` qui sont son identité.
static void armory_append_item_assignments( StringBuf& buf, const struct item& it ){
	StringBuf_Printf( &buf, "`identify`='%d',`refine`='%u',`attribute`='%u'",
		static_cast<int32>( it.identify ), static_cast<uint32>( static_cast<uint8>( it.refine ) ), static_cast<uint32>( static_cast<uint8>( it.attribute ) ) );

	for( int32 i = 0; i < MAX_SLOTS; i++ ){
		StringBuf_Printf( &buf, ",`card%d`='%u'", i, it.card[i] );
	}

	for( int32 i = 0; i < MAX_ITEM_RDM_OPT; i++ ){
		StringBuf_Printf( &buf, ",`option_id%d`='%d',`option_val%d`='%d',`option_parm%d`='%d'",
			i, static_cast<int32>( it.option[i].id ), i, static_cast<int32>( it.option[i].value ), i, static_cast<int32>( it.option[i].param ) );
	}

	StringBuf_Printf( &buf, ",`favorite`='%u',`bound`='%u',`enchantgrade`='%u'",
		static_cast<uint32>( static_cast<uint8>( it.favorite ) ), static_cast<uint32>( static_cast<uint8>( it.bound ) ), static_cast<uint32>( it.enchantgrade ) );
}

/// Les colonnes d'une ligne neuve, dans l'ordre d'armory_append_row_values().
static const char ARMORY_INSERT_COLUMNS[] =
	"`user_id`,`piece_no`,`state`,`nameid`,`unique_id`,`stored_by_account`,`stored_by_char`,"
	"`holder_account`,`holder_char`,"
	"`identify`,`refine`,`attribute`,`card0`,`card1`,`card2`,`card3`,"
	"`option_id0`,`option_val0`,`option_parm0`,`option_id1`,`option_val1`,`option_parm1`,"
	"`option_id2`,`option_val2`,`option_parm2`,`option_id3`,`option_val3`,`option_parm3`,"
	"`option_id4`,`option_val4`,`option_parm4`,`favorite`,`bound`,`enchantgrade`,`costume`";

/// Ajoute à `buf` les valeurs d'une ligne neuve, séparées par des virgules.
/// @param named chaque valeur reçoit un nom de colonne (`c0`, `c1`…) : la
///   première ligne d'une table dérivée doit nommer ses colonnes
static void armory_append_row_values( StringBuf& buf, uint32 user_id, uint32 piece_no, e_armory_piece_state state, const struct item& it,
	uint32 stored_by_account, uint32 stored_by_char, uint32 holder_account, uint32 holder_char, bool named ){
	int32 rank = 0;

	auto name = [&](){
		if( named ){
			StringBuf_Printf( &buf, " AS `c%d`", rank );
		}

		rank++;
	};
	auto add = [&]( int64 value ){
		StringBuf_Printf( &buf, "%s'%" PRId64 "'", rank == 0 ? "" : ",", value );
		name();
	};

	add( user_id );
	add( piece_no );
	add( static_cast<uint32>( state ) );
	add( it.nameid );
	// Le seul champ qui dépasse un entier signé de 64 bits.
	StringBuf_Printf( &buf, ",'%" PRIu64 "'", it.unique_id );
	name();
	add( stored_by_account );
	add( stored_by_char );
	add( holder_account );
	add( holder_char );
	add( static_cast<int32>( it.identify ) );
	add( static_cast<uint8>( it.refine ) );
	add( static_cast<uint8>( it.attribute ) );

	for( int32 i = 0; i < MAX_SLOTS; i++ ){
		add( it.card[i] );
	}

	for( int32 i = 0; i < MAX_ITEM_RDM_OPT; i++ ){
		add( it.option[i].id );
		add( it.option[i].value );
		add( it.option[i].param );
	}

	add( static_cast<uint8>( it.favorite ) );
	add( static_cast<uint8>( it.bound ) );
	add( it.enchantgrade );
	add( armory_family_of( it.nameid ) );
}

/// Ajoute à `buf` la condition qui fait tenir `count` lignes neuves de cette
/// famille sous son plafond, jugée par la base au moment d'écrire.
static void armory_append_ceiling( StringBuf& buf, uint32 user_id, e_armory_family family, uint32 count ){
	StringBuf_Printf( &buf, "(SELECT COUNT(*) FROM `armory_piece` WHERE `user_id`='%u' AND `costume`='%u') + '%u' <= '%u'",
		user_id, static_cast<uint32>( family ), count, armory_family_max( family ) );
}

/// Écrit dans `buf` l'insertion d'une ligne neuve. UNE requête, conditionnelle :
/// la ligne n'entre que sous le plafond de sa famille, et la clé unique
/// (user_id, unique_id) écarte un exemplaire déjà là.
static void armory_build_insert( StringBuf& buf, uint32 user_id, uint32 piece_no, e_armory_piece_state state, const struct item& it,
	uint32 stored_by_account, uint32 stored_by_char, uint32 holder_account, uint32 holder_char ){
	StringBuf_Clear( &buf );
	StringBuf_Printf( &buf, "INSERT IGNORE INTO `armory_piece` (%s) SELECT ", ARMORY_INSERT_COLUMNS );
	armory_append_row_values( buf, user_id, piece_no, state, it, stored_by_account, stored_by_char, holder_account, holder_char, false );
	StringBuf_AppendStr( &buf, " FROM DUAL WHERE " );
	armory_append_ceiling( buf, user_id, armory_family_of( it.nameid ), 1 );
}

static void armory_transit_mark_uncited( uint32 user_id );

/// Supprime la ligne SORTIE qu'aucun set ne cite. Vrai si elle est partie.
/// La base juge dans la requête même : une pièce qu'un set cite garde sa
/// ligne. Une ligne rangée ne part jamais d'ici : elle est la pièce. Une ligne
/// en transit non plus : c'est la levée de son transit qui la jugera.
static bool armory_drop_unlisted_row( uint32 user_id, uint32 piece_no ){
	armory_transit_mark_uncited( user_id );

	if( Sql_Query( mmysql_handle,
			"DELETE FROM `armory_piece` WHERE `user_id`='%u' AND `piece_no`='%u' AND `state`='%u' "
			"AND NOT EXISTS (SELECT 1 FROM `armory_set_slot` AS `s` WHERE `s`.`user_id`='%u' AND `s`.`piece_no`='%u')",
			user_id, piece_no, static_cast<uint32>( ARMORY_PIECE_OUT ), user_id, piece_no ) != SQL_SUCCESS ){
		// Sans gravité pour la pièce : la ligne reste « sortie », et la pièce
		// la retrouvera si elle revient.
		Sql_ShowDebug( mmysql_handle );
		ShowWarning( "armory: the row of piece %u of user %u could not be deleted; it stays marked OUT.\n", piece_no, user_id );
		return false;
	}

	return Sql_NumRowsAffected( mmysql_handle ) > 0;
}

/// Supprime, parmi ces numéros, les lignes SORTIES qu'aucun set ne cite plus :
/// une lecture puis une suppression, quel que soit leur nombre.
/// @param gone reçoit les numéros dont la ligne est partie
static void armory_drop_unlisted_rows( uint32 user_id, const std::vector<uint32>& piece_nos, std::vector<uint32>& gone ){
	if( piece_nos.empty() ){
		return;
	}

	armory_transit_mark_uncited( user_id );

	StringBuf condition;

	StringBuf_Init( &condition );
	StringBuf_Printf( &condition, "`user_id`='%u' AND `state`='%u' AND `piece_no` IN (", user_id, static_cast<uint32>( ARMORY_PIECE_OUT ) );

	for( size_t i = 0; i < piece_nos.size(); i++ ){
		StringBuf_Printf( &condition, "%s'%u'", i == 0 ? "" : ",", piece_nos[i] );
	}

	StringBuf_Printf( &condition,
		") AND NOT EXISTS (SELECT 1 FROM `armory_set_slot` AS `s` WHERE `s`.`user_id`='%u' AND `s`.`piece_no`=`armory_piece`.`piece_no`)", user_id );

	if( Sql_Query( mmysql_handle, "SELECT `piece_no` FROM `armory_piece` WHERE %s", StringBuf_Value( &condition ) ) != SQL_SUCCESS ){
		// Sans gravité pour les pièces : les lignes restent « sorties ».
		Sql_ShowDebug( mmysql_handle );
		return;
	}

	std::vector<uint32> candidates;
	char* data = nullptr;

	while( Sql_NextRow( mmysql_handle ) == SQL_SUCCESS ){
		if( Sql_GetData( mmysql_handle, 0, &data, nullptr ) == SQL_SUCCESS && data != nullptr ){
			candidates.push_back( static_cast<uint32>( strtoul( data, nullptr, 10 ) ) );
		}
	}

	Sql_FreeResult( mmysql_handle );

	if( candidates.empty() ){
		return;
	}

	// La suppression rejuge elle-même : elle ne retire que ce qui est encore
	// sorti et hors de tout set.
	if( Sql_Query( mmysql_handle, "DELETE FROM `armory_piece` WHERE %s", StringBuf_Value( &condition ) ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		ShowWarning( "armory: %d row(s) of user %u could not be deleted; they stay marked OUT.\n", static_cast<int32>( candidates.size() ), user_id );
		return;
	}

	if( Sql_NumRowsAffected( mmysql_handle ) == candidates.size() ){
		gone.insert( gone.end(), candidates.begin(), candidates.end() );
		return;
	}

	// Moins de lignes parties que lues : chacune se relit.
	std::unordered_map<uint32, s_armory_piece> rows;

	if( armory_select_many( user_id, candidates, rows ) ){
		for( const uint32 piece_no : candidates ){
			if( rows.find( piece_no ) == rows.end() ){
				gone.push_back( piece_no );
			}
		}
	}
}

/// Tire `count` numéros locaux qui se suivent et rend le PREMIER ; 0 si la base
/// échoue. Un numéro tiré puis inemployé est perdu, et c'est voulu : aucun ne
/// resert.
static uint32 armory_next_piece_no( uint32 user_id, uint32 count = 1 ){
	if( count == 0 ){
		return 0;
	}

	if( Sql_Query( mmysql_handle,
			"INSERT INTO `armory_account` (`user_id`, `last_piece_no`) VALUES ('%u', LAST_INSERT_ID('%u')) "
			"ON DUPLICATE KEY UPDATE `last_piece_no` = LAST_INSERT_ID(`last_piece_no` + '%u')",
			user_id, count, count ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return 0;
	}

	const uint64 last = Sql_LastInsertId( mmysql_handle );

	return last >= count ? static_cast<uint32>( last - count + 1 ) : 0;
}

/* ------------------------------------------------------------------------- *
 * Le transit
 * ------------------------------------------------------------------------- */

/// Une pièce qu'un geste a déplacée et dont la sauvegarde n'est pas accusée.
struct s_armory_transit_piece {
	uint32 piece_no;
	uint64 unique_id;
	bool leaving; ///< reprise (ARMORY_PIECE_LEAVING) ; sinon rangée (ARMORY_PIECE_ENTERING)
};

/// Les pièces qu'un geste a déplacées, et la sauvegarde du sac qui les porte.
struct s_armory_transit {
	uint32 user_id = 0;
	uint32 account_id = 0;
	uint32 char_id = 0;
	/// Les accusés du compte de jeu à laisser venir, le sien compris. 0 : aucune
	/// sauvegarde partie ne porte encore le geste, la prochaine le portera.
	uint32 acks_left = 0;
	/// La sauvegarde est accusée, et la levée a échoué en base : elle se rejoue.
	bool confirmed = false;
	/// Une pièce reprise peut n'être citée par aucun set : la levée en juge.
	bool uncited = false;
	std::vector<s_armory_transit_piece> pieces;
};

/// Une pièce reprise qui a quitté le sac par une autre voie sans que sa ligne
/// ait pu être dite « sortie » : elle ne se résout JAMAIS en « rangée ».
struct s_armory_gone_piece {
	uint32 char_id;
	uint32 user_id;
	uint32 piece_no;
};

// Tout ce qui suit vit dans la mémoire de CE processus : l'armurerie suppose un
// seul map-server. Un second ne verrait ni les transits du premier ni ses
// sauvegardes en vol, et résoudrait contre un sac que l'autre fait bouger.

/// Les gestes dont l'accusé n'est pas venu. Une poignée à tout instant.
static std::vector<s_armory_transit> armory_transits;
/// Les pièces que le geste EN COURS a déplacées : elles deviennent un transit
/// quand il sauvegarde le sac.
static s_armory_transit armory_moving;
/// Une sauvegarde du sac partie au char-server et non accusée.
struct s_armory_save_in_flight {
	uint32 char_id;
	/// Ce qu'elle porte : toute entrée au sac de rang inférieur ou égal à
	/// celui-ci (armory_entry_seq à son départ).
	uint64 entered;
};
/// account_id -> chaque sauvegarde du sac partie au char-server et non
/// accusée, dans l'ordre des départs. L'accusé ne nomme que le compte de jeu :
/// c'est la tête de la file qu'il accuse.
static std::unordered_map<uint32, std::deque<s_armory_save_in_flight>> armory_saves_in_flight;
/// Le rang de la dernière entrée au sac, tous personnages confondus. Il ne
/// recule jamais : l'accusé d'une sauvegarde partie avant une entrée ne peut
/// pas la couvrir, même si l'entrée du personnage a été effacée entre-temps.
static uint64 armory_entry_seq = 0;
/// Le rang de la dernière entrée au sac d'un personnage, et le plus haut rang
/// qu'une sauvegarde accusée de son sac porte. Le sac est sauvegardé quand le
/// second atteint le premier.
struct s_armory_bag_entries {
	uint32 account_id = 0;
	uint64 entered = 0;
	uint64 saved = 0;
};
/// char_id -> les personnages dont le sac n'est pas sauvegardé : une poignée.
static std::unordered_map<uint32, s_armory_bag_entries> armory_bag_entries;
/// Vrai pendant que l'armurerie rend elle-même une pièce au sac : sa ligne est
/// l'endroit où elle est en base, son entrée ne compte pas.
static bool armory_own_entry = false;

/// unique_id -> la pièce partie par une autre voie, ligne non écrite.
static std::unordered_map<uint64, s_armory_gone_piece> armory_gone_ids;
/// unique_id -> char_id : les pièces reprises dont le transit n'est pas levé.
/// C'est ce que regarde chaque objet qui quitte un sac ; vide hors de l'instant
/// qui sépare un retrait de son accusé.
static std::unordered_map<uint64, uint32> armory_leaving_ids;
/// char_id -> comptes Moonlight : les personnages dont un transit est resté en
/// plan, à résoudre à leur prochain chargement.
static std::unordered_map<uint32, std::unordered_set<uint32>> armory_stranded;
/// L'exemplaire que l'armurerie retire elle-même du sac en cet instant : pour
/// lui seul, ce n'est pas une autre voie. 0 hors de cet instant.
static uint64 armory_own_unique_id = 0;

/// Un dépôt qui a échoué en laissant peut-être sa ligne en transit, la pièce
/// restée au sac : la ligne doit être défaite, et ne l'a pas pu.
struct s_armory_owed_undo {
	uint32 account_id;
	uint32 char_id;
	uint32 user_id;
	uint32 piece_no;
	uint64 unique_id;
	/// La pièce revenait à sa ligne, qui reprend cet état ; sinon la ligne
	/// était neuve, et part.
	bool returned;
	e_armory_piece_state was_state;
};
/// Les défaites dues : une poignée, et aucune hors d'une panne de la base.
static std::vector<s_armory_owed_undo> armory_owed_undos;

/// Défait, si elle existe, la ligne en transit que ce dépôt a peut-être
/// écrite : celle d'une pièce neuve part, celle d'une pièce qui revenait
/// reprend son état. Faux si la base échoue encore.
static bool armory_undo_deposit( const s_armory_owed_undo& owed ){
	int32 undone;

	if( owed.returned ){
		undone = Sql_Query( mmysql_handle,
			"UPDATE `armory_piece` SET `state`='%u',`holder_account`='%u',`holder_char`='%u',`moved_at`=NOW() "
			"WHERE `user_id`='%u' AND `piece_no`='%u' AND `unique_id`='%" PRIu64 "' AND `state`='%u' AND `holder_char`='%u'",
			static_cast<uint32>( owed.was_state ), owed.account_id, owed.char_id,
			owed.user_id, owed.piece_no, owed.unique_id, static_cast<uint32>( ARMORY_PIECE_ENTERING ), owed.char_id );
	}else{
		undone = Sql_Query( mmysql_handle,
			"DELETE FROM `armory_piece` WHERE `user_id`='%u' AND `piece_no`='%u' AND `unique_id`='%" PRIu64 "' AND `state`='%u' AND `holder_char`='%u'",
			owed.user_id, owed.piece_no, owed.unique_id, static_cast<uint32>( ARMORY_PIECE_ENTERING ), owed.char_id );
	}

	if( undone != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return false;
	}

	if( Sql_NumRowsAffected( mmysql_handle ) != 0 ){
		ShowInfo( "armory_deposit: the row of piece %u of user %u (unique_id %" PRIu64 "), left in transit by a failed deposit, is undone.\n",
			owed.piece_no, owed.user_id, owed.unique_id );
	}

	return true;
}

/// La ligne de ce dépôt doit être défaite. Le personnage la résout aussi à son
/// prochain chargement, contre son sac, si rien ne l'a défaite d'ici là.
static void armory_owe_undo( const map_session_data* sd, uint32 piece_no, uint64 unique_id, bool returned, e_armory_piece_state was_state ){
	armory_owed_undos.push_back( { sd->status.account_id, sd->status.char_id, sd->status.user_id, piece_no, unique_id, returned, was_state } );
	armory_stranded[sd->status.char_id].insert( sd->status.user_id );
}

/// Rejoue les défaites dues de ce personnage ; de cet exemplaire seulement si
/// `unique_id` n'est pas 0. Faux si l'une reste due.
static bool armory_settle_owed_undos( uint32 char_id, uint64 unique_id ){
	bool settled = true;

	for( auto owed = armory_owed_undos.begin(); owed != armory_owed_undos.end(); ){
		if( owed->char_id != char_id || ( unique_id != 0 && owed->unique_id != unique_id ) ){
			++owed;
		}else if( armory_undo_deposit( *owed ) ){
			owed = armory_owed_undos.erase( owed );
		}else{
			settled = false;
			++owed;
		}
	}

	return settled;
}

/// Une défaite est-elle due pour cette ligne de ce personnage ?
static bool armory_undo_owed( uint32 char_id, uint32 user_id, uint32 piece_no ){
	for( const s_armory_owed_undo& owed : armory_owed_undos ){
		if( owed.char_id == char_id && owed.user_id == user_id && owed.piece_no == piece_no ){
			return true;
		}
	}

	return false;
}

/// Un transit en mémoire porte-t-il cette pièce de ce personnage ?
static bool armory_transit_holds( uint32 char_id, uint32 user_id, uint32 piece_no );

/// Ce transit est-il celui que la session vient de faire, et que la mémoire
/// porte encore ? Une ligne en transit que rien ne porte — laissée telle quelle
/// au chargement, ou que le staff doit trancher — n'est à personne : son
/// personnage lui-même la voit « ailleurs » et ne peut ni la reprendre ni la
/// poser.
static bool armory_is_mine( const map_session_data* sd, const s_armory_piece& row ){
	return row.holder_char == sd->status.char_id && row.holder_account == sd->status.account_id &&
		armory_transit_holds( sd->status.char_id, sd->status.user_id, row.piece_no );
}

/// La session peut-elle reprendre cette pièce ? Rangée, ou qu'elle vient de
/// ranger elle-même et dont le transit n'est pas levé.
static bool armory_is_takeable( const map_session_data* sd, const s_armory_piece& row ){
	return row.state == ARMORY_PIECE_STORED || ( row.state == ARMORY_PIECE_ENTERING && armory_is_mine( sd, row ) );
}

/// La pièce, si elle est au sac de la session, revient-elle à cette ligne ?
/// Sortie, ou que la session vient de reprendre elle-même.
static bool armory_is_returnable( const map_session_data* sd, const s_armory_piece& row ){
	return row.state == ARMORY_PIECE_OUT || ( row.state == ARMORY_PIECE_LEAVING && armory_is_mine( sd, row ) );
}

/// La ligne telle que la session la voit : rien ne change pour qui porte le
/// transit, et les autres voient la pièce « ailleurs », chez lui.
static void armory_view( const map_session_data* sd, s_armory_piece& piece ){
	switch( piece.state ){
		case ARMORY_PIECE_LEAVING:
		// À trancher : ni rangée ni rendue, « ailleurs » pour tous.
		case ARMORY_PIECE_HELD_LEAVING:
		case ARMORY_PIECE_HELD_ENTERING:
			piece.state = ARMORY_PIECE_OUT;
			break;
		case ARMORY_PIECE_ENTERING:
			if( armory_is_mine( sd, piece ) ){
				piece.state = ARMORY_PIECE_STORED;
				piece.holder_account = 0;
				piece.holder_char = 0;
				piece.holder_name[0] = '\0';
			}else{
				piece.state = ARMORY_PIECE_OUT;
			}
			break;
		default:
			break;
	}
}

/// « 'a','b',… » : les numéros des pièces du transit qui vont dans ce sens.
static std::string armory_transit_numbers( const s_armory_transit& transit, bool leaving, size_t& count ){
	std::string list;

	count = 0;

	for( const s_armory_transit_piece& piece : transit.pieces ){
		if( piece.leaving == leaving ){
			list += count++ == 0 ? "'" : ",'";
			list += std::to_string( piece.piece_no );
			list += '\'';
		}
	}

	return list;
}

/// Le geste en cours a déplacé cette pièce : sa ligne vient d'être écrite en
/// transit.
/// @param cited un set la cite ; ne compte que pour une pièce reprise
static void armory_transit_note( const map_session_data* sd, uint32 piece_no, uint64 unique_id, bool leaving, bool cited ){
	if( !armory_moving.pieces.empty() && armory_moving.char_id != sd->status.char_id ){
		armory_transit_commit();
	}

	armory_moving.user_id = sd->status.user_id;
	armory_moving.account_id = sd->status.account_id;
	armory_moving.char_id = sd->status.char_id;
	armory_moving.uncited = armory_moving.uncited || ( leaving && !cited );
	armory_moving.pieces.push_back( { piece_no, unique_id, leaving } );

	if( leaving ){
		armory_leaving_ids[unique_id] = sd->status.char_id;
	}
}

/// Cette pièce n'est plus portée par aucun transit en mémoire du personnage :
/// un geste suivant l'a reprise à son compte, ou son transit vient d'être levé.
static void armory_transit_forget( uint32 char_id, uint32 user_id, uint32 piece_no ){
	auto strip = [&]( s_armory_transit& transit ){
		if( transit.char_id != char_id || transit.user_id != user_id ){
			return;
		}

		for( auto piece = transit.pieces.begin(); piece != transit.pieces.end(); ){
			if( piece->piece_no != piece_no ){
				++piece;
				continue;
			}

			const auto watched = armory_leaving_ids.find( piece->unique_id );

			if( piece->leaving && watched != armory_leaving_ids.end() && watched->second == char_id ){
				armory_leaving_ids.erase( watched );
			}

			piece = transit.pieces.erase( piece );
		}
	};

	strip( armory_moving );

	for( auto transit = armory_transits.begin(); transit != armory_transits.end(); ){
		strip( *transit );
		transit = transit->pieces.empty() ? armory_transits.erase( transit ) : transit + 1;
	}
}

/// Les pièces du geste en cours deviennent un transit, que la prochaine
/// sauvegarde du sac portera.
static void armory_transit_commit(){
	if( armory_moving.pieces.empty() ){
		armory_moving = {};
		return;
	}

	armory_moving.acks_left = 0;
	armory_moving.confirmed = false;
	armory_transits.push_back( armory_moving );
	armory_moving = {};
}

/// Un geste vient de défaire une citation : une pièce reprise dont le transit
/// attend peut n'être plus citée par aucun set. Sa levée en jugera.
static void armory_transit_mark_uncited( uint32 user_id ){
	if( armory_moving.user_id == user_id ){
		armory_moving.uncited = true;
	}

	for( s_armory_transit& transit : armory_transits ){
		if( transit.user_id == user_id ){
			transit.uncited = true;
		}
	}
}

/// Les identifiants des pièces reprises de ce transit ne sont plus surveillés.
static void armory_transit_unwatch( const s_armory_transit& transit ){
	for( const s_armory_transit_piece& piece : transit.pieces ){
		const auto watched = armory_leaving_ids.find( piece.unique_id );

		if( piece.leaving && watched != armory_leaving_ids.end() && watched->second == transit.char_id ){
			armory_leaving_ids.erase( watched );
		}
	}
}

/**
 * Lève un transit dont la sauvegarde est accusée : UNE écriture pour les pièces
 * rangées, une pour les pièces reprises — une de plus seulement si certaines
 * perdent leur ligne et d'autres la gardent. Chaque requête ne touche que les
 * lignes encore dans l'état de transit de ce personnage : la rejouer ne change
 * rien, et une pièce qu'un geste suivant a reprise à son compte est épargnée.
 *
 * @return faux si la base échoue : le transit reste, et se rejoue
 */
static bool armory_transit_lift( const s_armory_transit& transit ){
	size_t entering_count = 0;
	size_t leaving_count = 0;
	const std::string entering = armory_transit_numbers( transit, false, entering_count );
	const std::string leaving = armory_transit_numbers( transit, true, leaving_count );
	bool lifted = true;

	if( entering_count != 0 &&
		Sql_Query( mmysql_handle,
			"UPDATE `armory_piece` SET `state`='%u',`holder_account`='0',`holder_char`='0' "
			"WHERE `user_id`='%u' AND `state`='%u' AND `holder_char`='%u' AND `piece_no` IN (%s)",
			static_cast<uint32>( ARMORY_PIECE_STORED ), transit.user_id, static_cast<uint32>( ARMORY_PIECE_ENTERING ), transit.char_id, entering.c_str() ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		lifted = false;
	}

	if( leaving_count != 0 ){
		bool some_stay = true;

		// Une pièce reprise qu'aucun set ne cite n'a plus de ligne à tenir. La
		// base en juge dans la requête même, à cet instant.
		if( transit.uncited ){
			if( Sql_Query( mmysql_handle,
					"DELETE FROM `armory_piece` WHERE `user_id`='%u' AND `state`='%u' AND `holder_char`='%u' AND `piece_no` IN (%s) "
					"AND NOT EXISTS (SELECT 1 FROM `armory_set_slot` AS `s` WHERE `s`.`user_id`='%u' AND `s`.`piece_no`=`armory_piece`.`piece_no`)",
					transit.user_id, static_cast<uint32>( ARMORY_PIECE_LEAVING ), transit.char_id, leaving.c_str(), transit.user_id ) != SQL_SUCCESS ){
				Sql_ShowDebug( mmysql_handle );
				lifted = false;
			}else{
				some_stay = Sql_NumRowsAffected( mmysql_handle ) < leaving_count;
			}
		}

		if( some_stay &&
			Sql_Query( mmysql_handle,
				"UPDATE `armory_piece` SET `state`='%u' WHERE `user_id`='%u' AND `state`='%u' AND `holder_char`='%u' AND `piece_no` IN (%s)",
				static_cast<uint32>( ARMORY_PIECE_OUT ), transit.user_id, static_cast<uint32>( ARMORY_PIECE_LEAVING ), transit.char_id, leaving.c_str() ) != SQL_SUCCESS ){
			Sql_ShowDebug( mmysql_handle );
			lifted = false;
		}
	}

	if( !lifted ){
		ShowError( "armory: the transit of %d piece(s) of user %u, char %u could not be lifted though its save is acknowledged; it will be tried again at the next save of that account.\n",
			static_cast<int32>( transit.pieces.size() ), transit.user_id, transit.char_id );
		return false;
	}

	armory_transit_unwatch( transit );

	// La ligne d'une pièce partie par une autre voie dit enfin « sortie ».
	for( const s_armory_transit_piece& piece : transit.pieces ){
		const auto gone = armory_gone_ids.find( piece.unique_id );

		if( piece.leaving && gone != armory_gone_ids.end() && gone->second.char_id == transit.char_id ){
			armory_gone_ids.erase( gone );
		}
	}

	return true;
}

static bool armory_transit_holds( uint32 char_id, uint32 user_id, uint32 piece_no ){
	auto holds = [&]( const s_armory_transit& transit ){
		if( transit.char_id != char_id || transit.user_id != user_id ){
			return false;
		}

		for( const s_armory_transit_piece& piece : transit.pieces ){
			if( piece.piece_no == piece_no ){
				return true;
			}
		}

		return false;
	};

	if( holds( armory_moving ) ){
		return true;
	}

	for( const s_armory_transit& transit : armory_transits ){
		if( holds( transit ) ){
			return true;
		}
	}

	return false;
}

/// Le rang, à partir de 1, de la première sauvegarde en vol de ce personnage
/// dans la file de son compte de jeu ; 0 s'il n'en a aucune.
static uint32 armory_first_save_in_flight( const std::deque<s_armory_save_in_flight>& in_flight, uint32 char_id ){
	for( size_t i = 0; i < in_flight.size(); i++ ){
		if( in_flight[i].char_id == char_id ){
			return static_cast<uint32>( i + 1 );
		}
	}

	return 0;
}

void armory_on_item_entering( map_session_data* sd, int16 inv_index ){
	if( armory_disabled || armory_own_entry || sd == nullptr || inv_index < 0 || inv_index >= MAX_INVENTORY ){
		return;
	}

	const struct item_data* id = sd->inventory_data[inv_index];

	// Seul ce que l'armurerie pourrait prendre compte.
	if( id == nullptr || ( id->type != IT_WEAPON && id->type != IT_ARMOR ) || itemdb_isstackable2( id ) ){
		return;
	}

	s_armory_bag_entries& entries = armory_bag_entries[sd->status.char_id];

	entries.account_id = sd->status.account_id;
	entries.entered = ++armory_entry_seq;
}

bool armory_bag_saved( const map_session_data* sd ){
	nullpo_retr( false, sd );

	const auto entries = armory_bag_entries.find( sd->status.char_id );

	return entries == armory_bag_entries.end() || entries->second.saved >= entries->second.entered;
}

/// Demande la sauvegarde qui portera tout ce qui est entré au sac, sauf si
/// une sauvegarde déjà partie le porte.
static void armory_bag_request_save( map_session_data* sd ){
	const auto entries = armory_bag_entries.find( sd->status.char_id );

	if( entries == armory_bag_entries.end() ){
		return;
	}

	const auto in_flight = armory_saves_in_flight.find( sd->status.account_id );

	if( in_flight != armory_saves_in_flight.end() ){
		for( const s_armory_save_in_flight& save : in_flight->second ){
			if( save.char_id == sd->status.char_id && save.entered >= entries->second.entered ){
				return;
			}
		}
	}

	armory_save_inventory( sd, false );
}

/// Le sac n'est pas sauvegardé : aucune ligne ne s'écrit. La sauvegarde est
/// demandée, le geste se refuse, et sera rejoué ou réessayé.
static bool armory_bag_unsaved_refusal( map_session_data* sd ){
	if( armory_bag_saved( sd ) ){
		return false;
	}

	armory_bag_request_save( sd );

	return true;
}

bool armory_bag_ready( map_session_data* sd ){
	nullpo_retr( true, sd );

	return armory_disabled || !armory_bag_unsaved_refusal( sd );
}

void armory_on_inventory_save_sent( uint32 account_id, uint32 char_id ){
	std::deque<s_armory_save_in_flight>& in_flight = armory_saves_in_flight[account_id];

	in_flight.push_back( { char_id, armory_entry_seq } );

	// Une sauvegarde porte le sac entier de SON personnage : elle porte tout
	// geste de ce personnage qui l'a précédée, et aucun geste d'un autre. Les
	// accusés du compte de jeu reviennent dans l'ordre : le transit laisse
	// venir tous ceux qui précèdent le sien.
	for( s_armory_transit& transit : armory_transits ){
		if( transit.account_id == account_id && transit.char_id == char_id && transit.acks_left == 0 && !transit.confirmed ){
			transit.acks_left = static_cast<uint32>( in_flight.size() );
		}
	}
}

void armory_on_inventory_save_acked( uint32 account_id, bool success ){
	const auto in_flight = armory_saves_in_flight.find( account_id );
	const bool counted = in_flight != armory_saves_in_flight.end() && !in_flight->second.empty();
	// Le personnage dont les gestes qui attendent se rejouent, une fois tout ce
	// qui suit tenu à jour : son sac vient d'être sauvegardé, ou la sauvegarde
	// a échoué ou n'a pas tout porté, et doit repartir.
	uint32 replay_char = 0;

	if( counted ){
		const s_armory_save_in_flight save = in_flight->second.front();

		in_flight->second.pop_front();

		const auto entries = armory_bag_entries.find( save.char_id );

		if( !success ){
			replay_char = save.char_id;
		}else if( entries != armory_bag_entries.end() && save.entered > entries->second.saved ){
			entries->second.saved = save.entered;
			// Ce qui est entré depuis le départ de cette sauvegarde n'y est pas :
			// le geste rejoué la redemande.
			replay_char = save.char_id;

			if( entries->second.saved >= entries->second.entered ){
				armory_bag_entries.erase( entries );
			}
		}
	}

	for( size_t i = 0; i < armory_transits.size(); ){
		s_armory_transit& transit = armory_transits[i];
		bool due = false;

		if( transit.account_id == account_id ){
			if( transit.confirmed ){
				due = success;
			}else if( counted && transit.acks_left != 0 && --transit.acks_left == 0 ){
				if( success ){
					// Sa sauvegarde est en base.
					transit.confirmed = true;
					due = true;
				}else{
					// Sa sauvegarde a échoué. Une autre du même personnage,
					// déjà en vol, porte aussi le geste ; sinon la prochaine.
					transit.acks_left = armory_first_save_in_flight( in_flight->second, transit.char_id );
				}
			}
		}

		if( due && armory_transit_lift( transit ) ){
			armory_transits.erase( armory_transits.begin() + i );
		}else{
			i++;
		}
	}

	if( in_flight != armory_saves_in_flight.end() && in_flight->second.empty() ){
		armory_saves_in_flight.erase( in_flight );
	}

	if( replay_char != 0 ){
		map_session_data* sd = map_charid2sd( replay_char );

		if( sd != nullptr ){
			clif_moonlight_armory_replay( *sd, false );
		}
	}
}

void armory_on_charserver_disconnect( void ){
	armory_saves_in_flight.clear();

	// Ce qui était parti est peut-être écrit, peut-être perdu : seule une
	// sauvegarde nouvelle, accusée, lèvera ces transits.
	for( s_armory_transit& transit : armory_transits ){
		if( !transit.confirmed ){
			transit.acks_left = 0;
		}
	}
}

void armory_on_charserver_ready( void ){
	std::unordered_set<uint32> chars;

	for( const s_armory_transit& transit : armory_transits ){
		if( transit.acks_left == 0 && !transit.confirmed ){
			chars.insert( transit.char_id );
		}
	}

	// Seul le sac du personnage du transit le porte, et seulement s'il est
	// chargé : un sac en cours de chargement ne se sauvegarde pas.
	for( const uint32 char_id : chars ){
		map_session_data* sd = map_charid2sd( char_id );

		if( sd != nullptr && sd->state.pc_loaded ){
			chrif_save( sd, CSAVE_INVENTORY );
		}
	}
}

void armory_on_item_leaving( map_session_data* sd, const struct item& it ){
	if( ( armory_leaving_ids.empty() && armory_owed_undos.empty() ) || sd == nullptr || it.unique_id == 0 || it.unique_id == armory_own_unique_id ){
		return;
	}

	// Un dépôt échoué a peut-être laissé sa ligne en transit : elle dirait la
	// pièce à l'armurerie dès qu'elle ne serait plus au sac. Elle se défait
	// AVANT que la pièce parte ; si la base refuse encore, la défaite reste due,
	// et la résolution au chargement ne la dira pas rangée tant que le
	// map-server ne redémarre pas : la défaite due ne vit qu'en mémoire.
	if( !armory_owed_undos.empty() ){
		armory_settle_owed_undos( sd->status.char_id, it.unique_id );
	}

	if( armory_leaving_ids.empty() ){
		return;
	}

	const auto watched = armory_leaving_ids.find( it.unique_id );

	if( watched == armory_leaving_ids.end() || watched->second != sd->status.char_id ){
		return;
	}

	// La ligne de cette pièce dit « au sac de ce personnage ou à l'armurerie ».
	// Elle part ailleurs : la ligne doit dire « sortie » AVANT, sans quoi un
	// arrêt du map-server la rendrait à l'armurerie alors qu'un autre la tient.
	uint32 piece_no = 0;
	uint32 user_id = 0;

	auto search = [&]( const s_armory_transit& transit ){
		if( transit.char_id != sd->status.char_id ){
			return;
		}

		for( const s_armory_transit_piece& piece : transit.pieces ){
			if( piece.leaving && piece.unique_id == it.unique_id ){
				piece_no = piece.piece_no;
				user_id = transit.user_id;
			}
		}
	};

	search( armory_moving );

	for( const s_armory_transit& transit : armory_transits ){
		search( transit );
	}

	if( piece_no == 0 ){
		armory_leaving_ids.erase( watched );
		return;
	}

	if( Sql_Query( mmysql_handle,
			"UPDATE `armory_piece` SET `state`='%u' WHERE `user_id`='%u' AND `piece_no`='%u' AND `unique_id`='%" PRIu64 "' AND `state`='%u' AND `holder_char`='%u'",
			static_cast<uint32>( ARMORY_PIECE_OUT ), user_id, piece_no, it.unique_id, static_cast<uint32>( ARMORY_PIECE_LEAVING ), sd->status.char_id ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		ShowError( "armory: piece %u of user %u (unique_id %" PRIu64 ", item %u) leaves the inventory of char %u while its withdrawal is in transit, and the row could not be set to OUT. It is kept in memory and will never be resolved as STORED; if the map-server stops before its save is acknowledged, the piece may come back to the armory while someone else holds it.\n",
			piece_no, user_id, it.unique_id, it.nameid, sd->status.char_id );
		// Le transit reste : sa levée dira « sortie ». D'ici là, la résolution
		// au chargement ne doit pas la croire revenue à l'armurerie.
		armory_gone_ids[it.unique_id] = { sd->status.char_id, user_id, piece_no };
		return;
	}

	if( Sql_NumRowsAffected( mmysql_handle ) != 0 ){
		c_armory_log_scope scope;
		s_armory_log_line line( ARMORY_LOG_TRANSIT_EARLY );

		line.user_id = user_id;
		line.piece_no = piece_no;
		line.item = &it;
		armory_log_push( sd, line );

		if( armory_drop_unlisted_row( user_id, piece_no ) ){
			s_armory_log_line dropped( ARMORY_LOG_ROW_DROPPED );

			dropped.user_id = user_id;
			dropped.piece_no = piece_no;
			armory_log_push( sd, dropped );
		}
	}

	armory_transit_forget( sd->status.char_id, user_id, piece_no );
}

bool armory_on_inventory_loading( map_session_data* sd, const struct s_storage& bag ){
	nullpo_retr( true, sd );

	const uint32 char_id = sd->status.char_id;

	// Le sac qui arrive est celui de la base : rien n'y est entré depuis.
	armory_bag_entries.erase( char_id );

	if( armory_disabled ){
		return true;
	}

	// Le cas de tous, ou presque : aucun transit en plan, aucune requête.
	if( armory_stranded.find( char_id ) == armory_stranded.end() && armory_transits.empty() ){
		return true;
	}

	// Ce que la mémoire tient encore de ce personnage. Un transit dont la
	// sauvegarde est accusée se LÈVE : le mouvement a eu lieu, et le sac a pu
	// bouger depuis. Les autres se résolvent contre le sac qui arrive : ils
	// passent aussitôt parmi les transits en plan, que rien ci-dessous n'oublie
	// en sortant sur un échec.
	for( size_t i = 0; i < armory_transits.size(); ){
		const s_armory_transit& transit = armory_transits[i];

		if( transit.char_id != char_id ){
			i++;
			continue;
		}

		if( transit.confirmed ){
			if( !armory_transit_lift( transit ) ){
				return false;
			}
		}else{
			armory_stranded[char_id].insert( transit.user_id );
			armory_transit_unwatch( transit );
		}

		armory_transits.erase( armory_transits.begin() + i );
	}

	const auto stranded = armory_stranded.find( char_id );

	if( stranded == armory_stranded.end() ){
		return true;
	}

	// Résolu ou non, ce qui suit se rejoue tel quel au prochain chargement :
	// le personnage ne quitte les transits en plan qu'une fois tout résolu.
	const std::unordered_set<uint32> users = stranded->second;

	StringBuf buf;

	StringBuf_Init( &buf );
	StringBuf_Printf( &buf, "SELECT `user_id`, %s FROM `armory_piece` WHERE `user_id` IN (", ARMORY_ROW_COLUMNS );

	bool first = true;

	for( const uint32 user_id : users ){
		StringBuf_Printf( &buf, "%s'%u'", first ? "" : ",", user_id );
		first = false;
	}

	StringBuf_Printf( &buf, ") AND `state` IN ('%u','%u') AND `holder_char` = '%u'",
		static_cast<uint32>( ARMORY_PIECE_LEAVING ), static_cast<uint32>( ARMORY_PIECE_ENTERING ), char_id );

	if( Sql_QueryStr( mmysql_handle, StringBuf_Value( &buf ) ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		ShowError( "armory: the transits of char %u could not be read: its inventory is not given.\n", char_id );
		return false;
	}

	struct s_found {
		uint32 user_id;
		s_armory_piece row;
	};

	std::vector<s_found> found;
	bool complete = true;
	int32 fetched;

	while( ( fetched = Sql_NextRow( mmysql_handle ) ) == SQL_SUCCESS ){
		char* data = nullptr;
		s_found one = {};

		if( Sql_GetData( mmysql_handle, 0, &data, nullptr ) != SQL_SUCCESS || data == nullptr || !armory_read_row( one.row, false, 1 ) ){
			complete = false;
			break;
		}

		one.user_id = static_cast<uint32>( strtoul( data, nullptr, 10 ) );
		found.push_back( one );
	}

	if( fetched == SQL_ERROR ){
		Sql_ShowDebug( mmysql_handle );
		complete = false;
	}

	Sql_FreeResult( mmysql_handle );

	if( !complete ){
		ShowError( "armory: the transits of char %u could not be read whole: its inventory is not given.\n", char_id );
		return false;
	}

	// Le sac tel que le char-server vient de le lire : ce qui est sauvegardé.
	std::unordered_map<uint64, t_itemid> in_bag;

	for( const struct item& it : bag.u.items_inventory ){
		if( it.nameid != 0 && it.amount > 0 && it.unique_id != 0 ){
			in_bag[it.unique_id] = it.nameid;
		}
	}

	c_armory_log_scope scope;
	bool resolved = true;

	for( const s_found& one : found ){
		const s_armory_piece& row = one.row;
		const auto held = in_bag.find( row.item.unique_id );
		const bool is_in_bag = held != in_bag.end();
		s_armory_log_line line( ARMORY_LOG_TRANSIT_STUCK );

		line.user_id = one.user_id;
		line.piece_no = row.piece_no;
		line.item = &row.item;
		line.detail = static_cast<int32>( row.state );

		// Le même identifiant sur un AUTRE objet n'est pas cette pièce, et ne
		// prouve pas non plus qu'elle manque. Le personnage va jouer : son sac
		// ne tranchera plus jamais. La ligne est écrite À TRANCHER, et la base
		// le dit à quiconque la relira.
		if( is_in_bag && held->second != row.item.nameid ){
			if( Sql_Query( mmysql_handle,
					"UPDATE `armory_piece` SET `state`='%u' WHERE `user_id`='%u' AND `piece_no`='%u' AND `unique_id`='%" PRIu64 "' AND `state`='%u' AND `holder_char`='%u'",
					static_cast<uint32>( row.state == ARMORY_PIECE_LEAVING ? ARMORY_PIECE_HELD_LEAVING : ARMORY_PIECE_HELD_ENTERING ),
					one.user_id, row.piece_no, row.item.unique_id, static_cast<uint32>( row.state ), char_id ) != SQL_SUCCESS ){
				Sql_ShowDebug( mmysql_handle );
				resolved = false;
				continue;
			}

			if( Sql_NumRowsAffected( mmysql_handle ) != 0 ){
				ShowWarning( "armory: piece %u of user %u (unique_id %" PRIu64 ", item %u) is in transit and the inventory of char %u holds that unique_id on item %u: the row is held for the staff to settle.\n",
					row.piece_no, one.user_id, row.item.unique_id, row.item.nameid, char_id, held->second );
				armory_log_push( sd, line );
			}

			continue;
		}

		// Reprise, puis partie du sac par une autre voie sans que sa ligne ait
		// pu le dire : absente du sac, elle n'est pas revenue à l'armurerie.
		const auto gone = armory_gone_ids.find( row.item.unique_id );
		// Rangée par un dépôt qui a échoué, la pièce restée au sac : partie
		// depuis, elle n'est pas pour autant à l'armurerie.
		const bool undo_owed = row.state == ARMORY_PIECE_ENTERING && armory_undo_owed( char_id, one.user_id, row.piece_no );
		const bool left_early = row.state == ARMORY_PIECE_LEAVING && gone != armory_gone_ids.end() && gone->second.char_id == char_id;
		const bool is_gone = left_early || undo_owed;
		const bool is_out = is_in_bag || is_gone;

		if( Sql_Query( mmysql_handle,
				"UPDATE `armory_piece` SET `state`='%u',`holder_account`='%u',`holder_char`='%u',`moved_at`=NOW() "
				"WHERE `user_id`='%u' AND `piece_no`='%u' AND `unique_id`='%" PRIu64 "' AND `state`='%u' AND `holder_char`='%u'",
				static_cast<uint32>( is_out ? ARMORY_PIECE_OUT : ARMORY_PIECE_STORED ),
				is_out ? sd->status.account_id : 0, is_out ? char_id : 0,
				one.user_id, row.piece_no, row.item.unique_id, static_cast<uint32>( row.state ), char_id ) != SQL_SUCCESS ){
			Sql_ShowDebug( mmysql_handle );
			resolved = false;
			continue;
		}

		if( left_early ){
			armory_gone_ids.erase( gone );
		}

		if( Sql_NumRowsAffected( mmysql_handle ) == 0 ){
			continue; // la ligne a changé depuis sa lecture : rien n'a été écrit
		}

		ShowInfo( "armory: transit of piece %u of user %u (unique_id %" PRIu64 ", item %u, state %u) resolved at the load of char %u: %s.\n",
			row.piece_no, one.user_id, row.item.unique_id, row.item.nameid, static_cast<uint32>( row.state ), char_id,
			is_in_bag ? "in the inventory, the row is OUT" : is_gone ? "it left the inventory by another route, the row is OUT" : "not in the inventory, the row is STORED" );

		line.action = is_in_bag ? ARMORY_LOG_TRANSIT_TO_BAG : is_gone ? ARMORY_LOG_TRANSIT_EARLY : ARMORY_LOG_TRANSIT_TO_ARMORY;
		armory_log_push( sd, line );

		// Au sac, ou partie, et hors de tout set : la ligne n'a plus rien à tenir.
		if( is_out && armory_drop_unlisted_row( one.user_id, row.piece_no ) ){
			s_armory_log_line dropped( ARMORY_LOG_ROW_DROPPED );

			dropped.user_id = one.user_id;
			dropped.piece_no = row.piece_no;
			armory_log_push( sd, dropped );
		}
	}

	if( !resolved ){
		ShowError( "armory: a transit of char %u could not be resolved: its inventory is not given.\n", char_id );
		return false;
	}

	// Résolues contre le sac sauvegardé, les lignes des dépôts échoués ne
	// doivent plus rien.
	for( auto owed = armory_owed_undos.begin(); owed != armory_owed_undos.end(); ){
		owed = owed->char_id == char_id ? armory_owed_undos.erase( owed ) : owed + 1;
	}

	armory_stranded.erase( char_id );

	return true;
}

/// MySQL : la table nommée n'existe pas.
static const uint32 ARMORY_SQL_NO_SUCH_TABLE = 1146;
/// MySQL : la colonne nommée n'existe pas.
static const uint32 ARMORY_SQL_NO_SUCH_COLUMN = 1054;

/**
 * Relit la famille de chaque ligne contre la base d'objets : un objet devenu
 * costume, ou qui ne l'est plus, passe sous l'autre plafond au démarrage. Une
 * famille hors de 0 et 1, qu'aucun geste n'écrit, devient costume, comme toute
 * valeur non nulle ; puis une lecture des objets que la table porte, et une
 * écriture par famille qui change ; d'ordinaire, aucune.
 *
 * Un objet absent de la base d'objets garde la famille de ses lignes : un
 * fichier d'objets illisible ne vide pas l'étagère des costumes dans celle des
 * pièces, et ne fait pas déborder un plafond jusqu'au démarrage suivant.
 *
 * Le coût : un parcours de la table entière, qu'aucun index ne sert, une fois
 * par démarrage, et une écriture seulement quand la base d'objets a changé. Il
 * croît avec les lignes de toutes les armureries, sans toucher au jeu.
 *
 * Faux si la table n'a pas de colonne `costume` : elle date d'avant les deux
 * plafonds. Tout autre échec laisse les familles telles qu'elles ont été
 * écrites : un plafond qui compte une pièce de travers ne perd ni ne duplique
 * rien.
 */
static bool armory_family_resync( void ){
	if( Sql_Query( mmysql_handle, "UPDATE `armory_piece` SET `costume`='%u' WHERE `costume` NOT IN ('%u','%u')",
			static_cast<uint32>( ARMORY_FAMILY_COSTUME ), static_cast<uint32>( ARMORY_FAMILY_PIECE ), static_cast<uint32>( ARMORY_FAMILY_COSTUME ) ) != SQL_SUCCESS ||
		Sql_Query( mmysql_handle, "SELECT DISTINCT `nameid`,`costume` FROM `armory_piece`" ) != SQL_SUCCESS ){
		const uint32 code = Sql_GetError( mmysql_handle );

		Sql_ShowDebug( mmysql_handle );

		if( code == ARMORY_SQL_NO_SUCH_COLUMN ){
			return false;
		}

		ShowWarning( "armory: the families of the pieces could not be read back against the item database; the ceilings count them as they were written.\n" );
		return true;
	}

	// Les objets dont des lignes portent l'autre famille, par famille à écrire.
	std::vector<t_itemid> to_write[ARMORY_FAMILY_COUNT];
	// Les objets que la base d'objets ne connaît pas : leurs lignes ne bougent
	// pas. La lecture rend un objet par famille écrite : on compte les objets.
	std::set<t_itemid> unknown;

	while( Sql_NextRow( mmysql_handle ) == SQL_SUCCESS ){
		char* nameid_data = nullptr;
		char* family_data = nullptr;

		if( Sql_GetData( mmysql_handle, 0, &nameid_data, nullptr ) != SQL_SUCCESS || nameid_data == nullptr ||
			Sql_GetData( mmysql_handle, 1, &family_data, nullptr ) != SQL_SUCCESS || family_data == nullptr ){
			continue;
		}

		const t_itemid nameid = static_cast<t_itemid>( strtoul( nameid_data, nullptr, 10 ) );
		const e_armory_family written = strtoul( family_data, nullptr, 10 ) != 0 ? ARMORY_FAMILY_COSTUME : ARMORY_FAMILY_PIECE;
		const std::shared_ptr<item_data> idata = item_db.find( nameid );

		if( idata == nullptr ){
			unknown.insert( nameid );
			continue;
		}

		const e_armory_family family = armory_is_costume( idata.get() ) ? ARMORY_FAMILY_COSTUME : ARMORY_FAMILY_PIECE;

		if( family != written ){
			to_write[family].push_back( nameid );
		}
	}

	Sql_FreeResult( mmysql_handle );

	if( !unknown.empty() ){
		ShowWarning( "armory: %u item(s) of the armories are missing from the item database: their pieces keep the family they were written with.\n",
			static_cast<uint32>( unknown.size() ) );
	}

	for( const e_armory_family family : { ARMORY_FAMILY_PIECE, ARMORY_FAMILY_COSTUME } ){
		if( to_write[family].empty() ){
			continue;
		}

		StringBuf buf;

		StringBuf_Init( &buf );
		StringBuf_Printf( &buf, "UPDATE `armory_piece` SET `costume`='%u' WHERE `costume`<>'%u' AND `nameid` IN (",
			static_cast<uint32>( family ), static_cast<uint32>( family ) );

		for( size_t i = 0; i < to_write[family].size(); i++ ){
			StringBuf_Printf( &buf, "%s'%u'", i == 0 ? "" : ",", to_write[family][i] );
		}

		StringBuf_AppendStr( &buf, ")" );

		if( Sql_QueryStr( mmysql_handle, StringBuf_Value( &buf ) ) != SQL_SUCCESS ){
			Sql_ShowDebug( mmysql_handle );
			ShowWarning( "armory: the pieces of %u item(s) could not be moved under the ceiling of their family.\n", static_cast<uint32>( to_write[family].size() ) );
		}else{
			ShowStatus( "Armory: %" PRIu64 " piece(s) of %u item(s) now count as %s.\n", Sql_NumRowsAffected( mmysql_handle ),
				static_cast<uint32>( to_write[family].size() ), family == ARMORY_FAMILY_COSTUME ? "costumes" : "pieces" );
		}
	}

	return true;
}

static void armory_look_init();

/// Ce que chaque table lue ou écrite par les gestes doit porter, nommé.
struct s_armory_schema_table {
	const char* table;
	const char* columns;
};

static const s_armory_schema_table ARMORY_SCHEMA_TABLES[] = {
	{ "armory_account", "`user_id`,`last_piece_no`,`last_set_no`" },
	{ "armory_set", "`user_id`,`set_no`,`name`,`kind`,`sort_order`,`job`,`color`,`locked`" },
	{ "armory_set_slot", "`user_id`,`set_no`,`slot`,`piece_no`" },
};

/**
 * Les tables des gestes portent-elles ce que le code lit et écrit ? Les
 * colonnes nommées une à une, celles du journal comprises — sans lui, aucun
 * mouvement ne laisserait de trace —, et la clé unique (`user_id`,`unique_id`)
 * de `armory_piece`, dernier garde-fou de l'`INSERT IGNORE` d'un dépôt contre
 * un second exemplaire. Lu sans rien écrire.
 * @param why reçoit ce qui manque
 */
static bool armory_schema_holds( std::string& why ){
	auto columns_hold = [&]( const char* table, const char* columns ){
		const std::string query = std::string( "SELECT " ) + columns + " FROM `" + table + "` LIMIT 0";

		if( Sql_QueryStr( mmysql_handle, query.c_str() ) != SQL_SUCCESS ){
			const uint32 code = Sql_GetError( mmysql_handle );

			Sql_ShowDebug( mmysql_handle );
			why = std::string( "`" ) + table + ( code == ARMORY_SQL_NO_SUCH_TABLE ? "` does not exist" :
				code == ARMORY_SQL_NO_SUCH_COLUMN ? "` lacks a column the armory uses" : "` cannot be read" );
			return false;
		}

		Sql_FreeResult( mmysql_handle );
		return true;
	};

	for( const s_armory_schema_table& table : ARMORY_SCHEMA_TABLES ){
		if( !columns_hold( table.table, table.columns ) ){
			return false;
		}
	}

	if( !columns_hold( "armory_log", ( std::string( "`id`,`time`," ) + ARMORY_LOG_COLUMNS ).c_str() ) ){
		return false;
	}

	if( Sql_QueryStr( mmysql_handle, "SHOW INDEX FROM `armory_piece`" ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		why = "the keys of `armory_piece` cannot be read";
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

	const std::set<std::string> copy_key = { "user_id", "unique_id" };

	for( const auto& unique_key : unique_keys ){
		if( unique_key.second == copy_key ){
			return true;
		}
	}

	why = "`armory_piece` has no unique key on exactly (user_id, unique_id)";
	return false;
}

void do_init_armory( void ){
	armory_stranded.clear();
	armory_disabled = false;
	armory_gestures_closed = false;
	armory_look_init();

	// Toute ligne en transit, sans tri : son personnage la résoudra en se
	// chargeant, ligne par ligne. Personne n'est encore en jeu.
	if( Sql_Query( mmysql_handle, "SELECT DISTINCT `holder_char`,`user_id` FROM `armory_piece` WHERE `state` IN ('%u','%u')",
			static_cast<uint32>( ARMORY_PIECE_LEAVING ), static_cast<uint32>( ARMORY_PIECE_ENTERING ) ) != SQL_SUCCESS ){
		const uint32 code = Sql_GetError( mmysql_handle );

		Sql_ShowDebug( mmysql_handle );

		// Sans table, il n'y a ni pièce ni transit : l'armurerie est fermée, et
		// le reste du jeu ne paie rien.
		if( code == ARMORY_SQL_NO_SUCH_TABLE ){
			armory_disabled = true;
			ShowWarning( "armory: the table `armory_piece` does not exist (sql-files/armory.sql): the armory is CLOSED for this run.\n" );
			return;
		}

		ShowFatalError( "armory: the transits left behind could not be read (error %u). Starting without them would hand out inventories that had a transit to resolve: the map-server stops. Fix the table `armory_piece`, then start again.\n", code );
		exit( EXIT_FAILURE );
	}

	bool complete = true;
	int32 fetched;

	while( ( fetched = Sql_NextRow( mmysql_handle ) ) == SQL_SUCCESS ){
		char* char_data = nullptr;
		char* user_data = nullptr;

		if( Sql_GetData( mmysql_handle, 0, &char_data, nullptr ) != SQL_SUCCESS || char_data == nullptr ||
			Sql_GetData( mmysql_handle, 1, &user_data, nullptr ) != SQL_SUCCESS || user_data == nullptr ){
			complete = false;
			break;
		}

		armory_stranded[static_cast<uint32>( strtoul( char_data, nullptr, 10 ) )].insert( static_cast<uint32>( strtoul( user_data, nullptr, 10 ) ) );
	}

	if( fetched == SQL_ERROR ){
		Sql_ShowDebug( mmysql_handle );
		complete = false;
	}

	Sql_FreeResult( mmysql_handle );

	// Une moitié de liste laisserait donner un sac qui avait un transit.
	if( !complete ){
		ShowFatalError( "armory: the transits left behind could not be read whole: the map-server stops.\n" );
		exit( EXIT_FAILURE );
	}

	if( !armory_stranded.empty() ){
		ShowWarning( "armory: %u character(s) left pieces in transit; each is resolved when it loads. `@armoryadmin transit` shows the transits that never will.\n",
			static_cast<uint32>( armory_stranded.size() ) );
	}

	// Sans la colonne des familles, aucune ligne ne se lit ni ne s'écrit, pas
	// même pour résoudre un transit au chargement d'un personnage.
	if( !armory_family_resync() ){
		ShowFatalError( "armory: the table `armory_piece` has no column `costume`: it predates the ceiling of costumes. Apply sql-files/upgrade_armory_costume.sql (MariaDB only), then start again.\n" );
		exit( EXIT_FAILURE );
	}

	// Sans la marque et le verrou, aucun set ne se lit : ni la liste d'une
	// ouverture, ni un geste de set.
	if( Sql_QueryStr( mmysql_handle, "SELECT `color`,`locked` FROM `armory_set` LIMIT 0" ) != SQL_SUCCESS ){
		const uint32 code = Sql_GetError( mmysql_handle );

		Sql_ShowDebug( mmysql_handle );

		if( code == ARMORY_SQL_NO_SUCH_COLUMN ){
			ShowFatalError( "armory: the table `armory_set` has no column `color` or `locked`: it predates the style of sets. Apply sql-files/upgrade_armory_set_style.sql (MariaDB only), then start again.\n" );
			exit( EXIT_FAILURE );
		}

		ShowWarning( "armory: the columns of `armory_set` could not be checked (error %u).\n", code );
	}else{
		Sql_FreeResult( mmysql_handle );
	}

	// Le reste de ce que les gestes lisent et écrivent. Ce qui manque n'arrête
	// pas le map-server : les transits doivent se résoudre, et ils ne lisent
	// que `armory_piece`. Ce sont les gestes qui ferment.
	std::string why;

	if( !armory_schema_holds( why ) ){
		armory_gestures_closed = true;
		ShowError( "armory: %s (sql-files/armory.sql and its upgrade files): the armory is CLOSED to every gesture for this run; the transits left behind still resolve.\n", why.c_str() );
	}
}

/* ------------------------------------------------------------------------- *
 * Ce qui entre
 * ------------------------------------------------------------------------- */

e_armory_result armory_check_item( map_session_data* sd, int16 inv_index ){
	nullpo_retr( ARMORY_FAIL, sd );

	if( inv_index < 0 || inv_index >= MAX_INVENTORY ){
		return ARMORY_FAIL;
	}

	const struct item& it = sd->inventory.u.items_inventory[inv_index];
	const struct item_data* id = sd->inventory_data[inv_index];

	if( it.nameid == 0 || it.amount <= 0 || id == nullptr ){
		return ARMORY_FAIL;
	}

	// Un costume est une armure dont l'emplacement est un emplacement de costume.
	if( ( id->type != IT_WEAPON && id->type != IT_ARMOR ) || itemdb_isstackable2( id ) || it.amount != 1 ){
		return ARMORY_NOT_EQUIPMENT;
	}

	if( it.expire_time != 0 ){
		return ARMORY_RENTAL;
	}

	// Liée au compte de jeu : elle circule. Liée à une guilde, à un groupe ou à
	// un personnage : l'armurerie la sortirait de ce à quoi elle est liée.
	if( it.bound != BOUND_NONE && it.bound != BOUND_ACCOUNT ){
		return ARMORY_BOUND;
	}

	if( it.equipSwitch != 0 ){
		return ARMORY_EQUIP_SWITCH;
	}

	// Un objet qui s'enfile seul en entrant au sac ferait courir son script
	// entre l'écriture d'un retrait et la sauvegarde : il n'entre pas.
	if( id->flag.autoequip ){
		return ARMORY_NOT_STORABLE;
	}

	// La fiche de l'objet, et celle de chaque carte qu'il porte : le même juge
	// que le storage.
	if( !itemdb_canstore( &it, pc_get_group_level( sd ) ) ){
		return ARMORY_NOT_STORABLE;
	}

	// Sans identifiant, la ligne ne saurait pas dire quel exemplaire elle tient,
	// ni le sac sauvegardé si la pièce l'a quitté.
	if( it.unique_id == 0 ){
		return ARMORY_NO_UNIQUE_ID;
	}

	return ARMORY_OK;
}

/// Sauvegarde le sac, et pousse la sauvegarde vers le char-server sans attendre
/// le prochain tour de boucle ni jamais bloquer. Les pièces que le geste vient
/// de déplacer restent en transit jusqu'à l'accusé de cette sauvegarde. Aucun
/// script ne doit courir entre une écriture de `armory_piece` et cet appel.
void armory_save_inventory( map_session_data* sd, bool last ){
	nullpo_retv( sd );

	// Le transit existe AVANT que la sauvegarde parte : c'est son envoi qui le
	// lie à elle.
	if( last ){
		armory_transit_commit();
	}

	chrif_save( sd, CSAVE_INVENTORY );
	chrif_push_fifo();
}

/// Retire du personnage la pièce PORTÉE de cette place, sous les refus de qui
/// la retire à la main, et vérifie que la place tient encore le même objet : le
/// script de retrait d'un objet peut toucher au sac.
static bool armory_unequip( map_session_data* sd, int16 inv_index ){
	const t_itemid nameid = sd->inventory.u.items_inventory[inv_index].nameid;
	const uint64 unique_id = sd->inventory.u.items_inventory[inv_index].unique_id;

	if( armory_unequip_locked( sd, inv_index ) || !pc_unequipitem( sd, inv_index, 1 ) ){
		return false;
	}

	const struct item& it = sd->inventory.u.items_inventory[inv_index];

	return it.nameid == nameid && it.unique_id == unique_id && it.equip == 0;
}

/* ------------------------------------------------------------------------- *
 * Ranger
 * ------------------------------------------------------------------------- */

/**
 * Une requête qui range a échoué : la base l'a-t-elle appliquée quand même ?
 * Une requête validée dont la réponse se perd laisse la ligne « rangée » et la
 * pièce au sac. La ligne se relit donc avant de répondre.
 *
 * Elle a eu lieu si la ligne de cet exemplaire est en transit vers
 * l'armurerie, par cette session, et porte l'objet du sac. Une ligne pareille qui existait déjà serait une
 * duplication : le sac perd alors sa copie, et c'est ce qu'il faut.
 *
 * Si la relecture échoue aussi, l'état est INCONNU : le dépôt échoue, la pièce
 * reste au sac — jamais de perte — et le journal le note. Si l'écriture avait
 * eu lieu, la ligne dirait en transit une pièce restée au sac : sa défaite est
 * due (armory_owe_undo), rejouée avant que la pièce parte et à chaque geste.
 *
 * @param expected_piece_no le numéro tiré pour une ligne neuve, 0 pour une
 *   pièce qui revient
 * @param was la ligne d'une pièce qui revient, telle qu'elle était ; nullptr
 *   pour une ligne neuve
 * @param piece_no reçoit le numéro de la ligne
 */
static bool armory_deposit_took_place( map_session_data* sd, const struct item& it, uint32 expected_piece_no, const s_armory_piece* was, uint32& piece_no ){
	s_armory_piece row;

	switch( armory_select_one( sd->status.user_id, "unique_id", it.unique_id, row ) ){
		case ARMORY_READ_FOUND:
			break;
		case ARMORY_READ_NONE:
			return false;
		default:
			ShowError( "armory_deposit: UNKNOWN STATE for unique_id %" PRIu64 " (item %u) of user %u, char %u: the write failed and the row could not be read back. The piece stays in the inventory; check `armory_piece` by hand.\n",
				it.unique_id, it.nameid, sd->status.user_id, sd->status.char_id );
			armory_log_piece( sd, ARMORY_LOG_UNKNOWN_STATE, was != nullptr ? was->piece_no : expected_piece_no, it, ARMORY_LOG_DEPOSIT );

			if( was != nullptr ){
				armory_owe_undo( sd, was->piece_no, it.unique_id, true, was->state );
			}else{
				armory_owe_undo( sd, expected_piece_no, it.unique_id, false, ARMORY_PIECE_OUT );
			}

			return false;
	}

	if( row.state != ARMORY_PIECE_ENTERING || row.item.nameid != it.nameid ||
		row.stored_by_account != sd->status.account_id || row.stored_by_char != sd->status.char_id ||
		( expected_piece_no != 0 && row.piece_no != expected_piece_no ) ){
		return false;
	}

	ShowWarning( "armory_deposit: the write of piece %u (unique_id %" PRIu64 ", item %u) of user %u reported an error but took place; the deposit goes on.\n",
		row.piece_no, it.unique_id, it.nameid, sd->status.user_id );
	piece_no = row.piece_no;

	return true;
}

/// Le même exemplaire est déjà RANGÉ ici. Il ne peut pas exister deux fois :
/// c'est le signe d'une duplication, à lire — une fois : chaque essai de la
/// ranger de nouveau la redirait.
static void armory_note_duplicate_deposit( map_session_data* sd, const struct item& it, uint32 stored_piece_no ){
	if( !armory_note_once( ARMORY_LOG_DUPLICATE_DEPOSIT, it.unique_id, stored_piece_no ) ){
		return;
	}

	ShowWarning( "armory_deposit: DUPLICATE unique_id %" PRIu64 " (item %u, refine %d) refused for user %u, account %u, char %u: this armory already holds that unique_id.\n",
		it.unique_id, it.nameid, static_cast<int32>( it.refine ), sd->status.user_id, sd->status.account_id, sd->status.char_id );
	armory_log_piece( sd, ARMORY_LOG_DUPLICATE_DEPOSIT, stored_piece_no, it );
}

/**
 * Le sac perd la pièce que la base vient d'accepter. Si le sac refuse, la ligne
 * est défaite : elle dirait « rangée » d'une pièce restée au sac.
 *
 * @param returned la pièce est revenue à sa ligne ; sinon la ligne est neuve
 * @param was_state l'état qu'avait la ligne d'une pièce qui revient
 */
static bool armory_take_from_bag( map_session_data* sd, int16 inv_index, const struct item& it, uint32 piece_no, bool returned, e_armory_piece_state was_state = ARMORY_PIECE_OUT ){
	// L'armurerie retire CET exemplaire elle-même : pour lui, ce n'est pas
	// « une autre voie ». Tout autre objet que ce retrait ferait partir du sac
	// reste jugé comme partout.
	armory_own_unique_id = it.unique_id;

	const bool taken = pc_delitem( sd, inv_index, 1, 0, 4, LOG_TYPE_STORAGE ) == 0;

	armory_own_unique_id = 0;

	if( taken ){
		// Un retrait de cette pièce dont le transit attendait encore n'a plus
		// rien à lever : la ligne est repartie vers l'armurerie.
		armory_transit_forget( sd->status.char_id, sd->status.user_id, piece_no );
		armory_transit_note( sd, piece_no, it.unique_id, false, true );
		return true;
	}

	const uint32 user_id = sd->status.user_id;
	int32 undone;

	if( returned ){
		undone = Sql_Query( mmysql_handle,
			"UPDATE `armory_piece` SET `state`='%u',`holder_account`='%u',`holder_char`='%u',`moved_at`=NOW() "
			"WHERE `user_id`='%u' AND `unique_id`='%" PRIu64 "' AND `state`='%u'",
			static_cast<uint32>( was_state ), sd->status.account_id, sd->status.char_id,
			user_id, it.unique_id, static_cast<uint32>( ARMORY_PIECE_ENTERING ) );
	}else{
		undone = Sql_Query( mmysql_handle,
			"DELETE FROM `armory_piece` WHERE `user_id`='%u' AND `piece_no`='%u' AND `unique_id`='%" PRIu64 "'",
			user_id, piece_no, it.unique_id );
	}

	if( undone != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		ShowError( "armory_deposit: unique_id %" PRIu64 " (item %u) of user %u is BOTH in the armory and in the inventory of char %u: the row could not be undone after a failed pc_delitem.\n",
			it.unique_id, it.nameid, user_id, sd->status.char_id );
		armory_log_piece( sd, ARMORY_LOG_BOTH_PLACES, piece_no, it );
		armory_owe_undo( sd, piece_no, it.unique_id, returned, was_state );
	}

	return false;
}

/// La ligne telle que le dépôt vient de l'écrire.
static void armory_fill_stored( s_armory_piece& piece, const map_session_data* sd, uint32 piece_no, const struct item& it ){
	piece = {};
	piece.piece_no = piece_no;
	piece.state = ARMORY_PIECE_STORED;
	piece.item = it;
	piece.item.equip = 0;
	piece.stored_by_account = sd->status.account_id;
	piece.stored_by_char = sd->status.char_id;
	piece.family = armory_family_of( it.nameid );
}

/**
 * Range la pièce de la place `inv_index`, sans sauvegarder le sac.
 *
 * La ligne est écrite EN TRANSIT : elle ne vaut « rangée » qu'une fois la
 * sauvegarde du sac accusée par le char-server.
 *
 * @param known_out la ligne de cet exemplaire, sortie ou que la session vient
 *   de reprendre (armory_is_returnable), si l'appelant vient de la lire sous le
 *   verrou ; nullptr : le dépôt la cherche lui-même
 */
static e_armory_result armory_deposit_one( map_session_data* sd, int16 inv_index, s_armory_piece* piece, const s_armory_piece* known_out ){
	e_armory_result check = armory_gate( sd );

	if( check == ARMORY_OK ){
		check = armory_check_item( sd, inv_index );
	}

	if( check != ARMORY_OK ){
		return check;
	}

	const bool worn = sd->inventory.u.items_inventory[inv_index].equip != 0;

	// Une pièce retenue sur le personnage ne se range pas : le refus se donne
	// avant de rien lire.
	if( worn && armory_unequip_locked( sd, inv_index ) ){
		return ARMORY_EQUIP_LOCKED;
	}

	// La pièce n'est peut-être pas en base : aucune ligne.
	if( armory_bag_unsaved_refusal( sd ) ){
		return ARMORY_UNAVAILABLE;
	}

	const uint32 user_id = sd->status.user_id;

	// 1. Ce que l'armurerie sait de cet exemplaire : il REVIENT (sa ligne est
	//    sortie), il est un doublon (sa ligne est rangée), ou il est neuf.
	bool returned = known_out != nullptr;
	s_armory_piece was = {}; // la ligne sortie, telle qu'elle était

	if( returned ){
		was = *known_out;
	}else{
		const struct item& seen = sd->inventory.u.items_inventory[inv_index];
		const e_armory_family family = armory_family_of( seen.nameid );
		s_armory_counts counts;
		std::unordered_map<uint64, s_armory_piece> rows;

		if( !armory_lookup( user_id, { seen.unique_id }, counts, rows ) ){
			return ARMORY_FAIL;
		}

		const auto found = rows.find( seen.unique_id );

		if( found != rows.end() ){
			// Rangée, ou en transit chez un autre : cet exemplaire a déjà sa
			// place, et ce n'est pas le sac de cette session.
			if( !armory_is_returnable( sd, found->second ) ){
				if( !armory_note_held_twin( sd, found->second, seen ) ){
					armory_note_duplicate_deposit( sd, seen, found->second.piece_no );
				}

				return ARMORY_DUPLICATE;
			}

			was = found->second;
			returned = true;
		}else if( !counts.fits( family, 1 ) ){
			return armory_family_full( family );
		}
	}

	// 2. Ranger une pièce portée la retire du personnage : sous les refus qu'il
	//    rencontrerait en la retirant à la main, APRÈS que le doublon et le
	//    plafond sont jugés — un refus ne déshabille personne — et AVANT de
	//    rien écrire. Son script de retrait court ici : plus aucun ne court
	//    entre l'écriture et la sauvegarde du sac.
	if( worn ){
		if( !armory_unequip( sd, inv_index ) ){
			return ARMORY_EQUIP_LOCKED;
		}

		// Le script a pu changer ce que le geste permet.
		check = armory_gate( sd );

		if( check == ARMORY_OK ){
			check = armory_check_item( sd, inv_index );
		}

		if( check != ARMORY_OK ){
			return check;
		}
	}

	const struct item it = sd->inventory.u.items_inventory[inv_index];
	StringBuf buf;
	uint32 piece_no = 0;

	StringBuf_Init( &buf );

	if( returned ){
		// 3a. Une pièce qui revient retrouve sa ligne, donc son numéro et ses
		//     sets. La ligne reprend l'objet tel qu'il revient, `nameid`
		//     compris : une réforme change l'objet d'une pièce sans changer son
		//     identité. Une ligne « sortie » ne vaut pas objet, la reprendre ne
		//     duplique rien. Sa famille suit l'objet ; elle était déjà comptée,
		//     son plafond ne la juge pas. UNE requête, conditionnelle.
		StringBuf_Printf( &buf, "UPDATE `armory_piece` SET `state`='%u',`nameid`='%u',`costume`='%u',",
			static_cast<uint32>( ARMORY_PIECE_ENTERING ), it.nameid, static_cast<uint32>( armory_family_of( it.nameid ) ) );
		armory_append_item_assignments( buf, it );
		StringBuf_Printf( &buf,
			",`stored_by_account`='%u',`stored_by_char`='%u',`holder_account`='%u',`holder_char`='%u',`moved_at`=NOW() "
			"WHERE `user_id`='%u' AND `piece_no`='%u' AND `unique_id`='%" PRIu64 "' AND `state`='%u'",
			sd->status.account_id, sd->status.char_id, sd->status.account_id, sd->status.char_id,
			user_id, was.piece_no, it.unique_id, static_cast<uint32>( was.state ) );

		if( Sql_QueryStr( mmysql_handle, StringBuf_Value( &buf ) ) != SQL_SUCCESS ){
			Sql_ShowDebug( mmysql_handle );

			// La requête a pu être validée et sa réponse perdue : la ligne
			// dirait « rangée » d'une pièce restée au sac.
			if( !armory_deposit_took_place( sd, it, 0, &was, piece_no ) ){
				return ARMORY_FAIL;
			}
		}else if( Sql_NumRowsAffected( mmysql_handle ) == 0 ){
			// Lue sortie, refusée à l'écriture : la table a changé sous le verrou.
			ShowWarning( "armory_deposit: piece %u of user %u changed between read and write (account %u, char %u) - refused.\n",
				was.piece_no, user_id, sd->status.account_id, sd->status.char_id );
			armory_log_piece( sd, ARMORY_LOG_CHANGED_UNDER, was.piece_no, it, ARMORY_LOG_DEPOSIT );
			return ARMORY_FAIL;
		}else{
			piece_no = was.piece_no;
		}
	}else{
		// 3b. Une pièce neuve pour cette armurerie. UNE requête, conditionnelle :
		//     elle juge de nouveau le plafond de sa famille et le doublon, seule
		//     à faire foi.
		const e_armory_family family = armory_family_of( it.nameid );

		piece_no = armory_next_piece_no( user_id );

		if( piece_no == 0 ){
			return ARMORY_FAIL;
		}

		armory_build_insert( buf, user_id, piece_no, ARMORY_PIECE_ENTERING, it, sd->status.account_id, sd->status.char_id,
			sd->status.account_id, sd->status.char_id );

		if( Sql_QueryStr( mmysql_handle, StringBuf_Value( &buf ) ) != SQL_SUCCESS ){
			Sql_ShowDebug( mmysql_handle );

			// Même fenêtre : la ligne a pu entrer sans que la réponse revienne.
			// Le numéro vient d'être tiré pour elle seule, il la prouve.
			uint32 written_no = 0;

			if( !armory_deposit_took_place( sd, it, piece_no, nullptr, written_no ) ){
				return ARMORY_FAIL;
			}
		}else if( Sql_NumRowsAffected( mmysql_handle ) == 0 ){
			// La base a dit non malgré la lecture : elle a changé entre-temps.
			s_armory_counts counts;
			std::unordered_map<uint64, s_armory_piece> rows;

			if( !armory_lookup( user_id, { it.unique_id }, counts, rows ) ){
				return ARMORY_FAIL;
			}

			const auto found = rows.find( it.unique_id );

			if( found != rows.end() ){
				if( !armory_note_held_twin( sd, found->second, it ) ){
					armory_note_duplicate_deposit( sd, it, found->second.piece_no );
				}

				return ARMORY_DUPLICATE;
			}

			return counts.fits( family, 1 ) ? ARMORY_FAIL : armory_family_full( family );
		}
	}

	// 4. La base a dit oui : le sac perd la pièce, et seulement maintenant.
	if( !armory_take_from_bag( sd, inv_index, it, piece_no, returned, was.state ) ){
		return ARMORY_FAIL;
	}

	// 5. Le mouvement a eu lieu : il s'écrit. Une pièce revenue modifiée laisse
	//    d'abord ce qu'elle était.
	if( returned && !armory_same_item( was.item, it ) ){
		armory_log_piece( sd, ARMORY_LOG_RETURN_WAS, piece_no, was.item );
	}

	armory_log_piece( sd, ARMORY_LOG_DEPOSIT, piece_no, it, returned ? 1 : 0 );
	armory_look_note( sd, piece_no, it );

	if( piece != nullptr ){
		armory_fill_stored( *piece, sd, piece_no, it );
	}

	return ARMORY_OK;
}

e_armory_result armory_deposit( map_session_data* sd, int16 inv_index, s_armory_piece* piece, bool save ){
	nullpo_retr( ARMORY_FAIL, sd );

	c_armory_log_scope scope;
	const e_armory_result result = armory_deposit_one( sd, inv_index, piece, nullptr );

	if( result == ARMORY_OK && save ){
		armory_save_inventory( sd );
	}

	return result;
}

e_armory_result armory_deposit_piece( map_session_data* sd, uint32 piece_no, s_armory_piece* piece, bool save ){
	nullpo_retr( ARMORY_FAIL, sd );

	c_armory_log_scope scope;
	e_armory_result check = armory_gate( sd );

	if( check != ARMORY_OK ){
		return check;
	}

	if( piece_no == 0 ){
		return ARMORY_NO_PIECE;
	}

	s_armory_piece row;

	switch( armory_select_one( sd->status.user_id, "piece_no", piece_no, row ) ){
		case ARMORY_READ_FOUND:
			break;
		case ARMORY_READ_NONE:
			return ARMORY_NO_PIECE;
		default:
			return ARMORY_FAIL;
	}

	// Rangée, ou que la session vient de ranger elle-même.
	if( armory_is_takeable( sd, row ) ){
		return ARMORY_ALREADY_STORED;
	}

	// Le numéro ne désigne qu'une ligne. La pièce se cherche dans le sac de la
	// session, et nulle part ailleurs ; le dépôt la rattache à cette ligne, que
	// son écriture revérifie par le même `unique_id`.
	const int16 inv_index = armory_find_in_bag( sd, row.item.unique_id );

	if( inv_index < 0 ){
		return ARMORY_NOT_IN_BAG;
	}

	// En transit chez un autre ET au sac de la session : deux exemplaires.
	if( !armory_is_returnable( sd, row ) ){
		if( !armory_note_held_twin( sd, row, sd->inventory.u.items_inventory[inv_index] ) ){
			armory_note_duplicate_deposit( sd, sd->inventory.u.items_inventory[inv_index], row.piece_no );
		}

		return ARMORY_DUPLICATE;
	}

	check = armory_deposit_one( sd, inv_index, piece, &row );

	if( check == ARMORY_OK && save ){
		armory_save_inventory( sd );
	}

	return check;
}

/**
 * Écrit d'UNE requête les lignes neuves d'un lot, numérotées à la suite depuis
 * `first_no`. La requête est conditionnelle comme celle d'une pièce seule :
 * le lot n'entre que s'il tient ENTIER sous le plafond de chaque famille qu'il
 * porte, et une clé écarte une ligne dont l'exemplaire ou le numéro est déjà là.
 *
 * @param state en transit vers l'armurerie, rangées par la session
 *   (ARMORY_PIECE_ENTERING), ou sorties et tenues par elle (ARMORY_PIECE_OUT)
 * @param written reçoit, par rang, si la ligne est en base
 * @return faux si l'état est inconnu : la requête a échoué et sa relecture aussi
 */
static bool armory_insert_batch( map_session_data* sd, e_armory_piece_state state, const std::vector<struct item>& items, uint32 first_no, std::vector<bool>& written ){
	const uint32 user_id = sd->status.user_id;
	const uint32 count = static_cast<uint32>( items.size() );
	const bool stored = state == ARMORY_PIECE_ENTERING;
	uint32 per_family[ARMORY_FAMILY_COUNT] = {};
	StringBuf buf;

	written.assign( items.size(), false );

	StringBuf_Init( &buf );
	StringBuf_Printf( &buf, "INSERT IGNORE INTO `armory_piece` (%s) SELECT * FROM (", ARMORY_INSERT_COLUMNS );

	for( uint32 i = 0; i < count; i++ ){
		StringBuf_AppendStr( &buf, i == 0 ? "SELECT " : " UNION ALL SELECT " );
		armory_append_row_values( buf, user_id, first_no + i, state, items[i],
			stored ? sd->status.account_id : 0, stored ? sd->status.char_id : 0,
			sd->status.account_id, sd->status.char_id, i == 0 );
		per_family[armory_family_of( items[i].nameid )]++;
	}

	StringBuf_AppendStr( &buf, ") AS `t` WHERE TRUE" );

	for( const e_armory_family family : { ARMORY_FAMILY_PIECE, ARMORY_FAMILY_COSTUME } ){
		if( per_family[family] != 0 ){
			StringBuf_AppendStr( &buf, " AND " );
			armory_append_ceiling( buf, user_id, family, per_family[family] );
		}
	}

	if( Sql_QueryStr( mmysql_handle, StringBuf_Value( &buf ) ) == SQL_SUCCESS ){
		if( Sql_NumRowsAffected( mmysql_handle ) == count ){
			written.assign( items.size(), true );
			return true;
		}
	}else{
		Sql_ShowDebug( mmysql_handle );
	}

	// Tout n'est pas entré, ou la réponse s'est perdue : les numéros viennent
	// d'être tirés pour ce lot seul. Une ligne est là si son numéro porte
	// l'exemplaire du lot, dans l'état écrit.
	if( Sql_Query( mmysql_handle,
			"SELECT `piece_no`,`unique_id` FROM `armory_piece` WHERE `user_id`='%u' AND `piece_no` BETWEEN '%u' AND '%u' AND `state`='%u' AND `%s`='%u'",
			user_id, first_no, first_no + count - 1, static_cast<uint32>( state ), stored ? "stored_by_char" : "holder_char", sd->status.char_id ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return false;
	}

	bool complete = true;
	int32 fetched;

	while( ( fetched = Sql_NextRow( mmysql_handle ) ) == SQL_SUCCESS ){
		char* data = nullptr;
		char* id_data = nullptr;

		if( Sql_GetData( mmysql_handle, 0, &data, nullptr ) != SQL_SUCCESS || data == nullptr ||
			Sql_GetData( mmysql_handle, 1, &id_data, nullptr ) != SQL_SUCCESS || id_data == nullptr ){
			complete = false;
			break;
		}

		const uint32 piece_no = static_cast<uint32>( strtoul( data, nullptr, 10 ) );

		if( piece_no >= first_no && piece_no - first_no < count && strtoull( id_data, nullptr, 10 ) == items[piece_no - first_no].unique_id ){
			written[piece_no - first_no] = true;
		}
	}

	if( fetched == SQL_ERROR ){
		Sql_ShowDebug( mmysql_handle );
		complete = false;
	}

	Sql_FreeResult( mmysql_handle );

	return complete;
}

/**
 * Range d'un LOT, sans sauvegarder le sac, les pièces de ces places qui ne
 * sont pas portées et que l'armurerie accepte : UNE lecture pour elles toutes,
 * puis un numéro pour toutes les pièces neuves et une écriture par famille, et
 * une écriture par pièce qui revient à sa ligne. L'appelant tient le verrou et
 * le geste.
 *
 * Une pièce refusée pour elle-même (un doublon) reste au sac sans arrêter le
 * lot ni compter dans ce qui reste : elle n'entrera jamais. Une pièce neuve que
 * le plafond de sa famille retient reste au sac et compte dans ce qui reste,
 * sans prendre de place dans le lot : l'autre famille se range quand même.
 *
 * @param max_pieces le lot range ce nombre de pièces au plus
 * @param stored reçoit les lignes des pièces rangées
 * @param remaining reçoit le nombre de pièces qui pourraient entrer et sont
 *   restées au sac, celles que leur plafond retient comprises
 * @param refusal s'il est donné, reçoit le premier refus propre à une pièce non
 *   portée, tel que son dépôt seul le rendrait (armory_check_item, ou
 *   ARMORY_DUPLICATE) ; il n'est pas touché si aucune ne l'est
 * @return ARMORY_OK, ou ce qui a retenu une pièce : un échec d'abord, puis
 *   ARMORY_FULL, puis ARMORY_COSTUMES_FULL ; ARMORY_UNAVAILABLE si le sac
 *   n'est pas sauvegardé, sans rien ranger
 */
static e_armory_result armory_deposit_places( map_session_data* sd, const std::vector<int16>& places, uint16 max_pieces,
	std::vector<s_armory_piece>& stored, uint16& remaining, e_armory_result* refusal = nullptr ){
	e_armory_result result = ARMORY_OK;

	auto refuse = [&]( e_armory_result why ){
		if( refusal != nullptr && *refusal == ARMORY_OK ){
			*refusal = why;
		}
	};
	// Les familles dont le plafond a retenu une pièce neuve.
	bool ceiling_hit[ARMORY_FAMILY_COUNT] = {};

	// Un échec dit d'abord ce qu'il est ; sinon le plafond qui a retenu une
	// pièce, celui des pièces avant celui des costumes.
	auto verdict = [&](){
		if( result != ARMORY_OK ){
			return result;
		}

		for( const e_armory_family family : { ARMORY_FAMILY_PIECE, ARMORY_FAMILY_COSTUME } ){
			if( ceiling_hit[family] ){
				return armory_family_full( family );
			}
		}

		return ARMORY_OK;
	};

	// 1. Ce que ces places offrent, et UNE lecture pour elles toutes — les
	//    comptes, et la ligne de chaque exemplaire que l'armurerie connaît déjà.
	std::vector<int16> candidates;
	std::vector<uint64> candidate_ids;

	for( const int16 i : places ){
		if( i < 0 || i >= MAX_INVENTORY || sd->inventory.u.items_inventory[i].equip != 0 ){
			continue;
		}

		const e_armory_result checked = armory_check_item( sd, i );

		if( checked != ARMORY_OK ){
			refuse( checked );
			continue;
		}

		candidates.push_back( i );
		candidate_ids.push_back( sd->inventory.u.items_inventory[i].unique_id );
	}

	if( candidates.empty() ){
		return ARMORY_OK;
	}

	// Les pièces ne sont peut-être pas en base : aucune ligne.
	if( armory_bag_unsaved_refusal( sd ) ){
		remaining += static_cast<uint16>( candidates.size() );
		return ARMORY_UNAVAILABLE;
	}

	const uint32 user_id = sd->status.user_id;
	s_armory_counts counts;
	std::unordered_map<uint64, s_armory_piece> rows;

	if( !armory_lookup( user_id, candidate_ids, counts, rows ) ){
		remaining += static_cast<uint16>( candidates.size() );
		return ARMORY_FAIL;
	}

	// 2. Ce que le lot range : les `max_pieces` premières pièces qui PEUVENT
	//    entrer. Un doublon ne le pourra jamais : il ne prend pas de place dans
	//    le lot et ne compte pas dans ce qui reste, sans quoi qui enchaîne les
	//    lots tant qu'il en reste ne s'arrêterait pas. Son anomalie s'écrit une
	//    fois, pas à chaque lot (armory_note_duplicate_deposit).

	// Les pièces neuves, rangées par famille : chaque famille s'écrit d'une
	// requête, sous son seul plafond.
	std::vector<int16> fresh_places[ARMORY_FAMILY_COUNT];
	std::vector<struct item> fresh_items[ARMORY_FAMILY_COUNT];
	std::unordered_set<uint64> seen;
	uint16 taken = 0;

	for( size_t i = 0; i < candidates.size(); i++ ){
		const int16 place = candidates[i];
		const auto found = rows.find( candidate_ids[i] );

		if( !seen.insert( candidate_ids[i] ).second ){
			// Deux pièces du sac portent le même identifiant : la seconde est
			// un doublon de la première, qui entre seule.
			armory_note_duplicate_deposit( sd, sd->inventory.u.items_inventory[place], 0 );
			refuse( ARMORY_DUPLICATE );
			continue;
		}

		if( found != rows.end() && !armory_is_returnable( sd, found->second ) ){
			if( !armory_note_held_twin( sd, found->second, sd->inventory.u.items_inventory[place] ) ){
				armory_note_duplicate_deposit( sd, sd->inventory.u.items_inventory[place], found->second.piece_no );
			}

			refuse( ARMORY_DUPLICATE );
			continue;
		}

		if( found == rows.end() ){
			const e_armory_family family = armory_family_of( sd->inventory.u.items_inventory[place].nameid );

			if( !counts.fits( family, static_cast<uint32>( fresh_places[family].size() ) + 1 ) ){
				// Le plafond de sa famille : cette pièce neuve n'entre pas, et
				// ne prend pas de place dans le lot. L'autre famille, et une
				// pièce qui revient, entrent encore.
				ceiling_hit[family] = true;
				remaining++;
				continue;
			}

			if( taken >= max_pieces ){
				remaining++;
				continue;
			}

			taken++;
			fresh_places[family].push_back( place );
			fresh_items[family].push_back( sd->inventory.u.items_inventory[place] );
			continue;
		}

		if( taken >= max_pieces ){
			remaining++;
			continue;
		}

		taken++;

		// Une pièce qui revient : sa ligne l'attend, elle se range seule.
		s_armory_piece piece;
		const e_armory_result deposited = armory_deposit_one( sd, place, &piece, &found->second );

		if( deposited == ARMORY_OK ){
			stored.push_back( piece );
		}else{
			result = deposited;
			remaining++;

			// Un échec de la base n'est pas un refus de la pièce.
			if( deposited != ARMORY_FAIL ){
				refuse( deposited );
			}
		}
	}

	// 3. Les pièces neuves : leurs numéros d'une requête, puis les lignes de
	//    chaque famille d'une autre. Le sac ne perd que les pièces dont la ligne
	//    est en base.
	const uint32 fresh_count = static_cast<uint32>( fresh_places[ARMORY_FAMILY_PIECE].size() + fresh_places[ARMORY_FAMILY_COSTUME].size() );

	if( fresh_count == 0 ){
		return verdict();
	}

	const uint32 first_no = armory_next_piece_no( user_id, fresh_count );

	if( first_no == 0 ){
		remaining += static_cast<uint16>( fresh_count );
		return ARMORY_FAIL;
	}

	uint32 family_first_no = first_no;

	for( const e_armory_family family : { ARMORY_FAMILY_PIECE, ARMORY_FAMILY_COSTUME } ){
		const std::vector<struct item>& items = fresh_items[family];
		const uint32 family_count = static_cast<uint32>( items.size() );
		const uint32 batch_first_no = family_first_no;

		family_first_no += family_count;

		if( family_count == 0 ){
			continue;
		}

		std::vector<bool> written;

		if( !armory_insert_batch( sd, ARMORY_PIECE_ENTERING, items, batch_first_no, written ) ){
			ShowError( "armory_deposit: UNKNOWN STATE for pieces %u to %u of user %u, char %u: the write failed and the rows could not be read back. The pieces stay in the inventory; check `armory_piece` by hand.\n",
				batch_first_no, batch_first_no + family_count - 1, user_id, sd->status.char_id );

			s_armory_log_line line( ARMORY_LOG_UNKNOWN_STATE );

			line.piece_no = batch_first_no;
			line.detail = ARMORY_LOG_DEPOSIT;
			line.amount = family_count;
			armory_log_push( sd, line );
			remaining += static_cast<uint16>( family_count );
			result = ARMORY_FAIL;

			for( uint32 i = 0; i < family_count; i++ ){
				armory_owe_undo( sd, batch_first_no + i, items[i].unique_id, false, ARMORY_PIECE_OUT );
			}

			continue;
		}

		// Une ligne que la base a écartée : UNE lecture dit pourquoi, pour toutes.
		std::vector<uint64> refused_ids;

		for( uint32 i = 0; i < family_count; i++ ){
			if( !written[i] ){
				refused_ids.push_back( items[i].unique_id );
			}
		}

		s_armory_counts counts_now;
		std::unordered_map<uint64, s_armory_piece> rows_now;
		const bool reread = refused_ids.empty() || armory_lookup( user_id, refused_ids, counts_now, rows_now );
		// Le lot d'une famille entre entier ou pas du tout sous son plafond :
		// seul un lot dont AUCUNE ligne n'est entrée a pu buter sur lui.
		const bool ceiling = reread && refused_ids.size() == family_count && !counts_now.fits( family, family_count );

		for( uint32 i = 0; i < family_count; i++ ){
			const uint32 piece_no = batch_first_no + i;

			if( !written[i] ){
				const auto twin = rows_now.find( items[i].unique_id );

				if( twin != rows_now.end() && !armory_is_returnable( sd, twin->second ) ){
					// L'exemplaire est entré entre la lecture et l'écriture : un
					// doublon, noté comme tel et qui ne compte pas dans ce qui reste.
					if( !armory_note_held_twin( sd, twin->second, items[i] ) ){
						armory_note_duplicate_deposit( sd, items[i], twin->second.piece_no );
					}

					continue;
				}

				remaining++;

				if( ceiling ){
					ceiling_hit[family] = true;
					continue;
				}

				// Ni doublon ni plafond : la table a changé sous le verrou, ou le
				// numéro tiré était déjà pris. Ce n'est pas « plein », et cela se lit.
				ShowWarning( "armory_deposit: the row of piece %u (unique_id %" PRIu64 ", item %u) of user %u was set aside by the database, neither as a duplicate nor by the ceiling (account %u, char %u).\n",
					piece_no, items[i].unique_id, items[i].nameid, user_id, sd->status.account_id, sd->status.char_id );
				armory_log_piece( sd, ARMORY_LOG_CHANGED_UNDER, piece_no, items[i], ARMORY_LOG_DEPOSIT );
				result = ARMORY_FAIL;
				continue;
			}

			if( !armory_take_from_bag( sd, fresh_places[family][i], items[i], piece_no, false ) ){
				result = ARMORY_FAIL;
				remaining++;
				continue;
			}

			armory_log_piece( sd, ARMORY_LOG_DEPOSIT, piece_no, items[i] );
			armory_look_note( sd, piece_no, items[i] );

			s_armory_piece piece;

			armory_fill_stored( piece, sd, piece_no, items[i] );
			stored.push_back( piece );
		}
	}

	return verdict();
}

e_armory_result armory_deposit_unworn( map_session_data* sd, uint16 max_pieces, std::vector<s_armory_piece>& stored, uint16& remaining ){
	nullpo_retr( ARMORY_FAIL, sd );

	stored.clear();
	remaining = 0;

	c_armory_log_scope scope;
	e_armory_result result = armory_gate( sd );

	if( result != ARMORY_OK ){
		return result;
	}

	armory_log_context( ARMORY_LOG_DEPOSIT_UNWORN );

	// Tout le sac, hors les favoris : le joueur les a marqués pour les garder
	// sous la main, ils ne partent ni ne comptent dans ce qui reste. Le lot ne
	// retient ensuite que ce qui n'est pas porté et que l'armurerie accepte.
	std::vector<int16> places;

	for( int16 i = 0; i < MAX_INVENTORY; i++ ){
		if( sd->inventory.u.items_inventory[i].nameid != 0 && sd->inventory.u.items_inventory[i].favorite == 0 ){
			places.push_back( i );
		}
	}

	result = armory_deposit_places( sd, places, max_pieces, stored, remaining );

	if( !stored.empty() ){
		s_armory_log_line line( ARMORY_LOG_DEPOSIT_UNWORN );

		line.amount = static_cast<uint32>( stored.size() );
		line.amount_left = remaining;
		line.first = true;
		armory_log_push( sd, line );
	}

	if( !stored.empty() ){
		armory_save_inventory( sd );
	}

	return result;
}

/* ------------------------------------------------------------------------- *
 * Reprendre
 * ------------------------------------------------------------------------- */

/**
 * Rend au sac la pièce de numéro `piece_no`, sans sauvegarder le sac.
 *
 * La ligne est écrite EN TRANSIT : elle ne vaut « sortie », ou ne part si aucun
 * set ne la cite, qu'une fois la sauvegarde du sac accusée par le char-server.
 *
 * @param known_stored la ligne de cette pièce, rangée ou que la session vient
 *   de ranger (armory_is_takeable), si l'appelant vient de la lire sous le
 *   verrou ; nullptr : le retrait la lit lui-même. L'écriture revérifie dans
 *   les deux cas que la ligne est dans l'état lu et porte cet exemplaire.
 * @param cited l'appelant sait qu'un set cite la pièce : sa ligne restera ;
 *   sinon le retrait le lit avec la ligne
 */
static e_armory_result armory_withdraw_one( map_session_data* sd, uint32 piece_no, const s_armory_piece* known_stored, bool cited, s_armory_piece* piece, bool* row_kept ){
	e_armory_result check = armory_gate( sd );

	if( check != ARMORY_OK ){
		return check;
	}

	const uint32 user_id = sd->status.user_id;
	s_armory_piece row;

	// La pièce se lit en base, à l'instant : c'est cette lecture qui sera
	// donnée au sac, et la requête d'après vérifie qu'elle vaut encore.
	if( piece_no == 0 ){
		return ARMORY_NO_PIECE;
	}

	if( known_stored != nullptr ){
		row = *known_stored;
	}else{
		switch( armory_select_one( user_id, "piece_no", piece_no, row, &cited ) ){
			case ARMORY_READ_FOUND:
				break;
			case ARMORY_READ_NONE:
				return ARMORY_NO_PIECE;
			default:
				return ARMORY_FAIL;
		}
	}

	// Sortie, ou en transit chez un autre : elle n'est pas là.
	if( !armory_is_takeable( sd, row ) ){
		return ARMORY_PIECE_AWAY;
	}

	// Une pièce n'est jamais à deux endroits : si la session tient déjà cet
	// exemplaire — au sac, au chariot ou dans un coffre —, la ligne « rangée »
	// en est un second, et il ne sort pas.
	const e_armory_held held = armory_find_held( sd, row.item.unique_id );

	if( held != ARMORY_HELD_NOWHERE ){
		ShowWarning( "armory_withdraw: DUPLICATE unique_id %" PRIu64 " (item %u): piece %u of user %u is stored AND already held by char %u (where %d) - refused.\n",
			row.item.unique_id, row.item.nameid, piece_no, user_id, sd->status.char_id, static_cast<int32>( held ) );
		armory_log_stored_and_held( sd, row, held );
		return ARMORY_DUPLICATE;
	}

	// Le sac se juge AVANT de toucher à la ligne : le refus courant ne doit pas
	// demander de réparation.
	const std::shared_ptr<item_data> id = item_db.find( row.item.nameid );

	if( id == nullptr ){
		return ARMORY_ITEM_GONE;
	}

	if( sd->weight + id->weight > sd->max_weight ){
		return ARMORY_OVERWEIGHT;
	}

	if( pc_inventoryblank( sd, id.get() ) == 0 ){
		return ARMORY_INVENTORY_FULL;
	}

	// UNE requête, conditionnelle : la ligne passe en transit vers le sac
	// seulement si elle est MAINTENANT dans l'état lu et porte encore
	// l'exemplaire lu.
	if( Sql_Query( mmysql_handle,
			"UPDATE `armory_piece` SET `state`='%u',`holder_account`='%u',`holder_char`='%u',`moved_at`=NOW() "
			"WHERE `user_id`='%u' AND `piece_no`='%u' AND `unique_id`='%" PRIu64 "' AND `state`='%u'",
			static_cast<uint32>( ARMORY_PIECE_LEAVING ), sd->status.account_id, sd->status.char_id,
			user_id, piece_no, row.item.unique_id, static_cast<uint32>( row.state ) ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );

		// La requête a pu être validée et sa réponse perdue : la ligne dirait
		// « sortie » d'une pièce qui n'est dans aucun sac. Elle se relit. Lue
		// rangée à l'instant, sous le verrou, elle n'est « sortie chez cette
		// session » que par cette requête.
		s_armory_piece now;

		switch( armory_select_one( user_id, "piece_no", piece_no, now ) ){
			case ARMORY_READ_FOUND:
				break;
			case ARMORY_READ_NONE:
				return ARMORY_FAIL;
			default:
				ShowError( "armory_withdraw: UNKNOWN STATE for piece %u of user %u (unique_id %" PRIu64 ", item %u): the write failed and the row could not be read back. Nothing was given to char %u; check `armory_piece` by hand.\n",
					piece_no, user_id, row.item.unique_id, row.item.nameid, sd->status.char_id );
				armory_log_piece( sd, ARMORY_LOG_UNKNOWN_STATE, piece_no, row.item, ARMORY_LOG_WITHDRAW );
				// Une ligne peut-être en transit que la mémoire ne porte pas : son
				// personnage la résout à son prochain chargement.
				armory_stranded[sd->status.char_id].insert( user_id );
				return ARMORY_FAIL;
		}

		if( now.state != ARMORY_PIECE_LEAVING || now.item.unique_id != row.item.unique_id ||
			now.holder_account != sd->status.account_id || now.holder_char != sd->status.char_id ){
			return ARMORY_FAIL;
		}

		ShowWarning( "armory_withdraw: the write of piece %u of user %u reported an error but took place; the withdrawal goes on.\n", piece_no, user_id );
	}else if( Sql_NumRowsAffected( mmysql_handle ) == 0 ){
		// Lue rangée, refusée à l'écriture : une autre session l'a prise malgré
		// le verrou, ou la table a été modifiée à la main.
		ShowWarning( "armory_withdraw: piece %u of user %u changed between read and write (account %u, char %u) - refused.\n",
			piece_no, user_id, sd->status.account_id, sd->status.char_id );
		armory_log_piece( sd, ARMORY_LOG_CHANGED_UNDER, piece_no, row.item, ARMORY_LOG_WITHDRAW );
		return ARMORY_PIECE_AWAY;
	}

	struct item it = row.item;

	// Sa ligne, en transit, est l'endroit où elle est en base : son entrée ne
	// rend pas le sac non sauvegardé.
	armory_own_entry = true;

	const e_additem_result added = pc_additem( sd, &it, 1, LOG_TYPE_STORAGE, it.favorite != 0 );

	armory_own_entry = false;

	if( added != ADDITEM_SUCCESS ){
		// Le sac a refusé : la ligne redevient ce qu'elle était.
		bool restored = false;

		if( Sql_Query( mmysql_handle,
				"UPDATE `armory_piece` SET `state`='%u',`holder_account`='%u',`holder_char`='%u',`moved_at`=NOW() "
				"WHERE `user_id`='%u' AND `piece_no`='%u' AND `unique_id`='%" PRIu64 "' AND `state`='%u'",
				static_cast<uint32>( row.state ), row.holder_account, row.holder_char,
				user_id, piece_no, row.item.unique_id, static_cast<uint32>( ARMORY_PIECE_LEAVING ) ) != SQL_SUCCESS ){
			Sql_ShowDebug( mmysql_handle );
		}else{
			restored = Sql_NumRowsAffected( mmysql_handle ) > 0;
		}

		if( !restored ){
			ShowError( "armory_withdraw: piece %u of user %u (unique_id %" PRIu64 ", item %u) is marked OUT but is in NO inventory: pc_additem failed (%d) for char %u and the row could not be restored.\n",
				piece_no, user_id, row.item.unique_id, row.item.nameid, static_cast<int32>( added ), sd->status.char_id );
			armory_log_piece( sd, ARMORY_LOG_OUT_NOWHERE, piece_no, row.item, static_cast<int32>( added ) );
			// Elle est restée en transit, et rien ne la porte : son personnage la
			// résout à son prochain chargement.
			armory_stranded[sd->status.char_id].insert( user_id );
		}

		return added == ADDITEM_OVERWEIGHT ? ARMORY_OVERWEIGHT : ARMORY_INVENTORY_FULL;
	}

	// La pièce est au sac, et sa ligne en transit jusqu'à l'accusé de la
	// sauvegarde. Citée par un set, elle restera, marquée sortie ; hors set,
	// elle partira à la levée du transit. Un dépôt de cette pièce dont le
	// transit attendait encore n'a plus rien à lever.
	const bool kept = cited;

	armory_transit_forget( sd->status.char_id, user_id, piece_no );
	armory_transit_note( sd, piece_no, row.item.unique_id, true, cited );

	armory_log_piece( sd, ARMORY_LOG_WITHDRAW, piece_no, row.item, kept ? 1 : 0 );

	if( row_kept != nullptr ){
		*row_kept = kept;
	}

	if( piece != nullptr ){
		*piece = row;
		piece->state = ARMORY_PIECE_OUT;
		piece->holder_account = sd->status.account_id;
		piece->holder_char = sd->status.char_id;
	}

	return ARMORY_OK;
}

e_armory_result armory_withdraw( map_session_data* sd, uint32 piece_no, s_armory_piece* piece, bool save, bool* row_kept ){
	nullpo_retr( ARMORY_FAIL, sd );

	c_armory_log_scope scope;
	const e_armory_result result = armory_withdraw_one( sd, piece_no, nullptr, false, piece, row_kept );

	if( result == ARMORY_OK && save ){
		armory_save_inventory( sd );
	}

	return result;
}

/* ------------------------------------------------------------------------- *
 * Lire
 * ------------------------------------------------------------------------- */

/// Lit toutes les lignes d'un compte Moonlight, par numéro croissant, avec le
/// nom de qui tient chaque pièce sortie.
/// @param for_session la liste d'une session : une pièce reprise hors de tout
///   set, dont la ligne ne tient plus que le temps de son transit, n'y est pas —
///   le retrait l'a déjà dite partie. Le staff, lui, la lit.
static e_armory_result armory_list_user( uint32 user_id, std::vector<s_armory_piece>& pieces, bool for_session ){
	pieces.clear();

	if( user_id == 0 ){
		return ARMORY_NO_ACCOUNT;
	}

	// Le nom de qui tient une pièce sortie se lit dans la même requête.
	if( Sql_Query( mmysql_handle,
			"SELECT %s, COALESCE((SELECT `c`.`name` FROM `char` AS `c` WHERE `c`.`char_id` = `armory_piece`.`holder_char`), ''), "
			"(`state` IN ('%u','%u') AND NOT EXISTS (SELECT 1 FROM `armory_set_slot` AS `s` WHERE `s`.`user_id` = `armory_piece`.`user_id` AND `s`.`piece_no` = `armory_piece`.`piece_no`)) "
			"FROM `armory_piece` WHERE `user_id` = '%u' ORDER BY `piece_no` ASC",
			ARMORY_ROW_COLUMNS, static_cast<uint32>( ARMORY_PIECE_LEAVING ), static_cast<uint32>( ARMORY_PIECE_HELD_LEAVING ), user_id ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return ARMORY_FAIL;
	}

	pieces.reserve( static_cast<size_t>( Sql_NumRows( mmysql_handle ) ) );

	bool complete = true;
	int32 fetched;

	while( ( fetched = Sql_NextRow( mmysql_handle ) ) == SQL_SUCCESS ){
		s_armory_piece piece;

		if( !armory_read_row( piece, true ) ){
			complete = false;
			break;
		}

		char* leaving_unlisted = nullptr;

		// La colonne qui suit celles de la ligne et le nom du porteur.
		if( Sql_GetData( mmysql_handle, ARMORY_ROW_COLUMN_COUNT + 1, &leaving_unlisted, nullptr ) != SQL_SUCCESS || leaving_unlisted == nullptr ){
			complete = false;
			break;
		}

		if( for_session && leaving_unlisted[0] == '1' ){
			continue;
		}

		pieces.push_back( piece );
	}

	if( fetched == SQL_ERROR ){
		Sql_ShowDebug( mmysql_handle );
		complete = false;
	}

	Sql_FreeResult( mmysql_handle );

	if( !complete ){
		ShowError( "armory_list: the armory of user %u could not be read whole (%d row(s) read): no list is given.\n",
			user_id, static_cast<int32>( pieces.size() ) );
		pieces.clear();
		return ARMORY_FAIL;
	}

	return ARMORY_OK;
}

/**
 * Le filet de qui ouvre l'armurerie : une ligne « rangée » dont l'exemplaire
 * est dans son sac ou son chariot redevient « sortie », tenue par lui.
 *
 * Un dépôt coupé avant sa sauvegarde ne passe plus par ici : sa ligne est en
 * transit, et se résout au chargement du personnage. Reste ce qu'aucun transit
 * ne décrit — une ligne écrite à la main, un transit levé à tort : la table dit
 * « rangée », le sac tient la pièce. L'exemplaire n'existe qu'une fois, et
 * c'est le sac qui le tient. Une ligne en transit n'est jamais touchée ici. Une
 * ligne qu'aucun set ne cite n'a plus rien à tenir : elle part, et quitte la
 * liste. Chaque ligne redressée laisse une anomalie au journal.
 */
static void armory_reconcile_held( map_session_data* sd, std::vector<s_armory_piece>& pieces ){
	static const auto log_dropped = []( map_session_data* who, uint32 piece_no ){
		s_armory_log_line line( ARMORY_LOG_ROW_DROPPED );

		line.piece_no = piece_no;
		armory_log_push( who, line );
	};

	/// Où la session tient un exemplaire, et quel objet il est.
	struct s_held {
		e_armory_held where;
		const struct item* it;
	};

	std::unordered_map<uint64, s_held> held;

	for( const struct item& it : sd->cart.u.items_cart ){
		if( it.nameid != 0 && it.amount > 0 && it.unique_id != 0 ){
			held[it.unique_id] = { ARMORY_HELD_CART, &it };
		}
	}

	for( const struct item& it : sd->inventory.u.items_inventory ){
		if( it.nameid != 0 && it.amount > 0 && it.unique_id != 0 ){
			held[it.unique_id] = { ARMORY_HELD_BAG, &it };
		}
	}

	if( held.empty() ){
		return;
	}

	const uint32 user_id = sd->status.user_id;
	c_armory_log_scope scope;

	for( auto piece = pieces.begin(); piece != pieces.end(); ){
		const auto found = piece->state == ARMORY_PIECE_STORED ? held.find( piece->item.unique_id ) : held.end();

		if( found == held.end() ){
			++piece;
			continue;
		}

		// Le même identifiant sur un AUTRE objet, ou sur le même objet dans un
		// autre état — raffinement, cartes, options —, n'est pas cette pièce : un
		// identifiant réémis après un recul du compteur du personnage ne fait
		// toucher à la ligne de personne. Rien n'est écrit ; l'anomalie se lit,
		// son détail en négatif, une fois par séance et par pièce.
		if( !armory_same_item( *found->second.it, piece->item ) ){
			if( armory_note_once( ARMORY_LOG_STORED_AND_HELD, piece->item.unique_id, piece->piece_no ) ){
				ShowWarning( "armory_list: unique_id %" PRIu64 " is shared by piece %u (item %u, refine %d) of user %u, stored, and by item %u (refine %d) held by char %u: nothing is changed.\n",
					piece->item.unique_id, piece->piece_no, piece->item.nameid, static_cast<int32>( piece->item.refine ), user_id,
					found->second.it->nameid, static_cast<int32>( found->second.it->refine ), sd->status.char_id );
				armory_log_piece( sd, ARMORY_LOG_STORED_AND_HELD, piece->piece_no, piece->item, -static_cast<int32>( found->second.where ) );
			}

			++piece;
			continue;
		}

		ShowWarning( "armory_list: unique_id %" PRIu64 " (item %u), piece %u of user %u, was stored AND held by char %u (where %d): the row is set back to OUT.\n",
			piece->item.unique_id, piece->item.nameid, piece->piece_no, user_id, sd->status.char_id, static_cast<int32>( found->second.where ) );

		if( Sql_Query( mmysql_handle,
				"UPDATE `armory_piece` SET `state`='%u',`holder_account`='%u',`holder_char`='%u',`moved_at`=NOW() "
				"WHERE `user_id`='%u' AND `piece_no`='%u' AND `unique_id`='%" PRIu64 "' AND `state`='%u'",
				static_cast<uint32>( ARMORY_PIECE_OUT ), sd->status.account_id, sd->status.char_id,
				user_id, piece->piece_no, piece->item.unique_id, static_cast<uint32>( ARMORY_PIECE_STORED ) ) != SQL_SUCCESS ){
			Sql_ShowDebug( mmysql_handle );
			// La ligne reste rangée : le garde-fou du retrait refusera de la sortir.
			++piece;
			continue;
		}

		if( Sql_NumRowsAffected( mmysql_handle ) == 0 ){
			// La ligne a changé depuis sa lecture : rien n'a été écrit, rien n'est noté.
			++piece;
			continue;
		}

		// Un changement d'état s'écrit toujours : seul ce qui n'écrit rien se
		// dédoublonne.
		armory_log_piece( sd, ARMORY_LOG_STORED_AND_HELD, piece->piece_no, piece->item, static_cast<int32>( found->second.where ) );

		if( armory_drop_unlisted_row( user_id, piece->piece_no ) ){
			log_dropped( sd, piece->piece_no );
			piece = pieces.erase( piece );
			continue;
		}

		piece->state = ARMORY_PIECE_OUT;
		piece->holder_account = sd->status.account_id;
		piece->holder_char = sd->status.char_id;
		safestrncpy( piece->holder_name, sd->status.name, sizeof( piece->holder_name ) );
		++piece;
	}
}

e_armory_result armory_list( map_session_data* sd, std::vector<s_armory_piece>& pieces ){
	nullpo_retr( ARMORY_FAIL, sd );

	const e_armory_result result = armory_list_user( sd->status.user_id, pieces, true );

	// Seul qui tient le verrou redresse : personne d'autre n'écrit alors.
	if( result == ARMORY_OK && armory_is_open( sd ) && chrif_isconnected() ){
		armory_reconcile_held( sd, pieces );
	}

	// Un transit ne se montre pas : la pièce est rangée ou sur lui pour qui le
	// porte, ailleurs pour les autres.
	for( s_armory_piece& piece : pieces ){
		armory_view( sd, piece );
	}

	return result;
}

const char* armory_result_name( e_armory_result result ){
	switch( result ){
		case ARMORY_OK:             return "OK";
		case ARMORY_FAIL:           return "FAIL";
		case ARMORY_NO_ACCOUNT:     return "NO_ACCOUNT";
		case ARMORY_IN_USE:         return "IN_USE";
		case ARMORY_NOT_OPEN:       return "NOT_OPEN";
		case ARMORY_BUSY:           return "BUSY";
		case ARMORY_NO_PERMISSION:  return "NO_PERMISSION";
		case ARMORY_NOT_EQUIPMENT:  return "NOT_EQUIPMENT";
		case ARMORY_RENTAL:         return "RENTAL";
		case ARMORY_BOUND:          return "BOUND";
		case ARMORY_EQUIP_SWITCH:   return "EQUIP_SWITCH";
		case ARMORY_NOT_STORABLE:   return "NOT_STORABLE";
		case ARMORY_FULL:           return "FULL";
		case ARMORY_DUPLICATE:      return "DUPLICATE";
		case ARMORY_NO_PIECE:       return "NO_PIECE";
		case ARMORY_PIECE_AWAY:     return "PIECE_AWAY";
		case ARMORY_INVENTORY_FULL: return "INVENTORY_FULL";
		case ARMORY_OVERWEIGHT:     return "OVERWEIGHT";
		case ARMORY_ITEM_GONE:      return "ITEM_GONE";
		case ARMORY_UNAVAILABLE:    return "UNAVAILABLE";
		case ARMORY_TOO_FAST:       return "TOO_FAST";
		case ARMORY_NOT_IN_BAG:     return "NOT_IN_BAG";
		case ARMORY_ALREADY_STORED: return "ALREADY_STORED";
		case ARMORY_EQUIP_LOCKED:   return "EQUIP_LOCKED";
		case ARMORY_NO_SET:         return "NO_SET";
		case ARMORY_SETS_FULL:      return "SETS_FULL";
		case ARMORY_BAD_NAME:       return "BAD_NAME";
		case ARMORY_BAD_PLACE:      return "BAD_PLACE";
		case ARMORY_COSTUMES_FULL:  return "COSTUMES_FULL";
		case ARMORY_SET_LOCKED:     return "SET_LOCKED";
		case ARMORY_NO_UNIQUE_ID:   return "NO_UNIQUE_ID";
	}

	return "?";
}

/* ------------------------------------------------------------------------- *
 * Les sets
 * ------------------------------------------------------------------------- */

// Une place de l'étage Général est le rang du bit d'emplacement.
static_assert( EQP_HEAD_LOW == ( 1 << 0 ) && EQP_HAND_R == ( 1 << 1 ) && EQP_GARMENT == ( 1 << 2 ) && EQP_ACC_R == ( 1 << 3 ) &&
	EQP_ARMOR == ( 1 << 4 ) && EQP_HAND_L == ( 1 << 5 ) && EQP_SHOES == ( 1 << 6 ) && EQP_ACC_L == ( 1 << 7 ) &&
	EQP_HEAD_TOP == ( 1 << 8 ) && EQP_HEAD_MID == ( 1 << 9 ), "les places d'un set suivent le rang des bits d'emplacement" );

/// Le bit d'emplacement d'une place de set ; 0 si la place n'existe pas.
static uint32 armory_slot_bit( uint8 slot ){
	if( slot >= ARMORY_SET_SLOTS ){
		return 0;
	}

	const uint8 place = slot % ARMORY_SET_PLACES;

	if( slot / ARMORY_SET_PLACES == ARMORY_SET_GENERAL ){
		return 1u << place;
	}

	// L'étage Costume n'a que les places que le serveur sait habiller.
	switch( place ){
		case 0: return EQP_COSTUME_HEAD_LOW;
		case 2: return EQP_COSTUME_GARMENT;
		case 8: return EQP_COSTUME_HEAD_TOP;
		case 9: return EQP_COSTUME_HEAD_MID;
	}

	return 0;
}

/// Une plage de points de code Unicode, bornes comprises.
struct s_armory_codepoint_range {
	uint32 first;
	uint32 last;
};

/// Les blancs : permis dans un nom, rognés à ses bords, et un nom qui n'a
/// qu'eux est vide. Le motif braille vide en est un : il ne montre rien.
static const s_armory_codepoint_range ARMORY_NAME_BLANKS[] = {
	{ 0x0020, 0x0020 }, { 0x00A0, 0x00A0 }, { 0x1680, 0x1680 }, { 0x2000, 0x200A }, { 0x202F, 0x202F }, { 0x205F, 0x205F },
	{ 0x2800, 0x2800 }, { 0x3000, 0x3000 },
};

/// Ce qui ne se voit pas ou réordonne ce qui se voit : caractères de format,
/// marques de direction, sélecteurs de variante, remplisseurs. Deux noms
/// d'apparence identique ne doivent pas différer par eux.
static const s_armory_codepoint_range ARMORY_NAME_INVISIBLES[] = {
	{ 0x00AD, 0x00AD }, { 0x034F, 0x034F }, { 0x061C, 0x061C }, { 0x115F, 0x1160 }, { 0x17B4, 0x17B5 },
	{ 0x180B, 0x180F }, { 0x200B, 0x200F }, { 0x2028, 0x202E }, { 0x2060, 0x206F }, { 0x3164, 0x3164 },
	{ 0xFE00, 0xFE0F }, { 0xFEFF, 0xFEFF }, { 0xFFA0, 0xFFA0 }, { 0xFFF0, 0xFFFF }, { 0xE0000, 0xE0FFF },
};

/// Les diacritiques combinants : ils s'accrochent au caractère qui précède et
/// ne montrent rien seuls. Les blocs « combinants » d'Unicode, ceux qui servent
/// à toutes les écritures.
static const s_armory_codepoint_range ARMORY_NAME_COMBINING[] = {
	{ 0x0300, 0x036F }, { 0x0483, 0x0489 }, { 0x1AB0, 0x1AFF }, { 0x1DC0, 0x1DFF }, { 0x20D0, 0x20FF }, { 0xFE20, 0xFE2F },
};

template <size_t N>
static bool armory_codepoint_in( uint32 codepoint, const s_armory_codepoint_range ( &ranges )[N] ){
	for( const s_armory_codepoint_range& range : ranges ){
		if( codepoint >= range.first && codepoint <= range.last ){
			return true;
		}
	}

	return false;
}

/// Le nom d'un set tel qu'il s'écrit : sans blanc aux bords, en UTF-8 bien
/// formé, sans caractère de contrôle ni caractère invisible. Faux s'il est mal
/// formé, ou s'il ne montre rien : vide, fait de blancs seuls ou de
/// diacritiques sans caractère pour les porter. Un caractère coupé par la
/// limite d'octets est mal formé.
static bool armory_set_clean_name( const char* raw, size_t raw_len, char out[ARMORY_SET_NAME_LENGTH + 1] ){
	if( raw == nullptr ){
		return false;
	}

	const unsigned char* bytes = reinterpret_cast<const unsigned char*>( raw );
	const size_t count = strnlen( raw, std::min( raw_len, static_cast<size_t>( ARMORY_SET_NAME_LENGTH ) ) );
	// Les bornes du nom rogné : le premier octet du premier caractère qui
	// n'est pas un blanc, et l'octet qui suit le dernier.
	size_t first = count;
	size_t end = 0;
	bool visible = false;

	for( size_t i = 0; i < count; ){
		const unsigned char lead = bytes[i];
		size_t extra;
		uint32 codepoint;
		uint32 smallest;

		if( lead < 0x80 ){
			extra = 0;
			codepoint = lead;
			smallest = 0;
		}else if( ( lead & 0xE0 ) == 0xC0 ){
			extra = 1;
			codepoint = lead & 0x1F;
			smallest = 0x80;
		}else if( ( lead & 0xF0 ) == 0xE0 ){
			extra = 2;
			codepoint = lead & 0x0F;
			smallest = 0x800;
		}else if( ( lead & 0xF8 ) == 0xF0 ){
			extra = 3;
			codepoint = lead & 0x07;
			smallest = 0x10000;
		}else{
			return false;
		}

		if( count - i <= extra && extra != 0 ){
			return false;
		}

		for( size_t k = 1; k <= extra; k++ ){
			if( ( bytes[i + k] & 0xC0 ) != 0x80 ){
				return false;
			}

			codepoint = ( codepoint << 6 ) | ( bytes[i + k] & 0x3F );
		}

		// Ni forme trop longue, ni demi-codet, ni hors d'Unicode, ni contrôle
		// (C0, DEL, C1).
		if( codepoint < smallest || codepoint > 0x10FFFF || ( codepoint >= 0xD800 && codepoint <= 0xDFFF ) ||
			codepoint < 0x20 || ( codepoint >= 0x7F && codepoint < 0xA0 ) ){
			return false;
		}

		if( armory_codepoint_in( codepoint, ARMORY_NAME_INVISIBLES ) ){
			return false;
		}

		if( !armory_codepoint_in( codepoint, ARMORY_NAME_BLANKS ) ){
			first = std::min( first, i );
			end = i + extra + 1;
			visible = visible || !armory_codepoint_in( codepoint, ARMORY_NAME_COMBINING );
		}

		i += extra + 1;
	}

	if( !visible ){
		return false;
	}

	memcpy( out, bytes + first, end - first );
	out[end - first] = '\0';

	return true;
}

/// Lit les sets du compte Moonlight avec leurs places : tous, par rang puis
/// numéro, ou le seul set `set_no` s'il n'est pas nul.
static e_armory_read armory_set_read( uint32 user_id, uint16 set_no, std::vector<s_armory_set>& sets ){
	sets.clear();

	int32 queried;

	if( set_no != 0 ){
		queried = Sql_Query( mmysql_handle,
			"SELECT `set_no`,`kind`,`sort_order`,`job`,`name`,`color`,`locked` FROM `armory_set` WHERE `user_id` = '%u' AND `set_no` = '%u'",
			user_id, static_cast<uint32>( set_no ) );
	}else{
		queried = Sql_Query( mmysql_handle,
			"SELECT `set_no`,`kind`,`sort_order`,`job`,`name`,`color`,`locked` FROM `armory_set` WHERE `user_id` = '%u' ORDER BY `sort_order` ASC, `set_no` ASC",
			user_id );
	}

	if( queried != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return ARMORY_READ_ERROR;
	}

	bool complete = true;
	int32 fetched;

	static const size_t SET_COLUMNS = 7;

	while( ( fetched = Sql_NextRow( mmysql_handle ) ) == SQL_SUCCESS ){
		char* data[SET_COLUMNS] = {};
		size_t name_len = 0;

		for( size_t column = 0; column < SET_COLUMNS; column++ ){
			if( Sql_GetData( mmysql_handle, column, &data[column], column == 4 ? &name_len : nullptr ) != SQL_SUCCESS || data[column] == nullptr ){
				complete = false;
			}
		}

		if( !complete ){
			break;
		}

		s_armory_set set = {};

		set.set_no = static_cast<uint16>( strtoul( data[0], nullptr, 10 ) );
		set.kind = static_cast<uint8>( strtoul( data[1], nullptr, 10 ) );
		set.order = static_cast<uint16>( strtoul( data[2], nullptr, 10 ) );
		set.job = static_cast<uint16>( strtoul( data[3], nullptr, 10 ) );
		memcpy( set.name, data[4], std::min( name_len, static_cast<size_t>( ARMORY_SET_NAME_LENGTH ) ) );
		set.color = static_cast<uint8>( strtoul( data[5], nullptr, 10 ) );
		set.locked = strtoul( data[6], nullptr, 10 ) != 0;
		sets.push_back( set );
	}

	if( fetched == SQL_ERROR ){
		Sql_ShowDebug( mmysql_handle );
		complete = false;
	}

	Sql_FreeResult( mmysql_handle );

	if( !complete ){
		sets.clear();
		return ARMORY_READ_ERROR;
	}

	if( sets.empty() ){
		return ARMORY_READ_NONE;
	}

	if( set_no != 0 ){
		queried = Sql_Query( mmysql_handle,
			"SELECT `set_no`,`slot`,`piece_no` FROM `armory_set_slot` WHERE `user_id` = '%u' AND `set_no` = '%u'",
			user_id, static_cast<uint32>( set_no ) );
	}else{
		queried = Sql_Query( mmysql_handle,
			"SELECT `set_no`,`slot`,`piece_no` FROM `armory_set_slot` WHERE `user_id` = '%u'", user_id );
	}

	if( queried != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		sets.clear();
		return ARMORY_READ_ERROR;
	}

	std::unordered_map<uint16, size_t> ranks;

	for( size_t i = 0; i < sets.size(); i++ ){
		ranks.emplace( sets[i].set_no, i );
	}

	while( ( fetched = Sql_NextRow( mmysql_handle ) ) == SQL_SUCCESS ){
		char* data[3] = {};

		for( size_t column = 0; column < 3; column++ ){
			if( Sql_GetData( mmysql_handle, column, &data[column], nullptr ) != SQL_SUCCESS || data[column] == nullptr ){
				complete = false;
			}
		}

		if( !complete ){
			break;
		}

		const auto rank = ranks.find( static_cast<uint16>( strtoul( data[0], nullptr, 10 ) ) );
		const uint32 slot = static_cast<uint32>( strtoul( data[1], nullptr, 10 ) );

		// Une place d'un set disparu, ou hors des places : elle ne se montre pas.
		if( rank != ranks.end() && slot < ARMORY_SET_SLOTS ){
			sets[rank->second].pieces[slot] = static_cast<uint32>( strtoul( data[2], nullptr, 10 ) );
		}
	}

	if( fetched == SQL_ERROR ){
		Sql_ShowDebug( mmysql_handle );
		complete = false;
	}

	Sql_FreeResult( mmysql_handle );

	if( !complete ){
		sets.clear();
		return ARMORY_READ_ERROR;
	}

	return ARMORY_READ_FOUND;
}

/// Lit UN set du compte Moonlight. ARMORY_NO_SET s'il n'existe pas.
static e_armory_result armory_set_read_one( uint32 user_id, uint16 set_no, s_armory_set& set ){
	if( set_no == 0 ){
		return ARMORY_NO_SET;
	}

	std::vector<s_armory_set> sets;

	switch( armory_set_read( user_id, set_no, sets ) ){
		case ARMORY_READ_FOUND:
			set = sets.front();
			return ARMORY_OK;
		case ARMORY_READ_NONE:
			return ARMORY_NO_SET;
		default:
			return ARMORY_FAIL;
	}
}

e_armory_result armory_set_list( map_session_data* sd, std::vector<s_armory_set>& sets ){
	nullpo_retr( ARMORY_FAIL, sd );

	sets.clear();

	if( sd->status.user_id == 0 ){
		return ARMORY_NO_ACCOUNT;
	}

	if( armory_set_read( sd->status.user_id, 0, sets ) == ARMORY_READ_ERROR ){
		ShowError( "armory_set_list: the sets of user %u could not be read whole: no list is given.\n", sd->status.user_id );
		return ARMORY_FAIL;
	}

	return ARMORY_OK;
}

/// Combien de sets ce compte Moonlight a. Faux si la base échoue.
static bool armory_set_count( uint32 user_id, uint32& count ){
	count = 0;

	if( Sql_Query( mmysql_handle, "SELECT COUNT(*) FROM `armory_set` WHERE `user_id` = '%u'", user_id ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return false;
	}

	bool read = false;
	char* data = nullptr;

	if( Sql_NextRow( mmysql_handle ) == SQL_SUCCESS && Sql_GetData( mmysql_handle, 0, &data, nullptr ) == SQL_SUCCESS && data != nullptr ){
		count = static_cast<uint32>( strtoul( data, nullptr, 10 ) );
		read = true;
	}

	Sql_FreeResult( mmysql_handle );

	return read;
}

/// Le plus petit numéro de set que ce compte Moonlight n'emploie pas. 0 si la
/// base échoue ou qu'aucun n'est libre.
static uint32 armory_free_set_no( uint32 user_id ){
	if( Sql_Query( mmysql_handle,
			"SELECT MIN(`s`.`set_no` + 1) FROM (SELECT 0 AS `set_no` UNION ALL SELECT `set_no` FROM `armory_set` WHERE `user_id` = '%u') AS `s` "
			"WHERE `s`.`set_no` < '%u' AND NOT EXISTS (SELECT 1 FROM `armory_set` AS `x` WHERE `x`.`user_id` = '%u' AND `x`.`set_no` = `s`.`set_no` + 1)",
			user_id, static_cast<uint32>( UINT16_MAX ), user_id ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return 0;
	}

	uint32 set_no = 0;
	char* data = nullptr;

	if( Sql_NextRow( mmysql_handle ) == SQL_SUCCESS && Sql_GetData( mmysql_handle, 0, &data, nullptr ) == SQL_SUCCESS && data != nullptr ){
		set_no = static_cast<uint32>( strtoul( data, nullptr, 10 ) );
	}

	Sql_FreeResult( mmysql_handle );

	return set_no;
}

/// Tire le prochain numéro de set du compte Moonlight. 0 si la base échoue.
/// Un numéro de set ne resert pas tant que le compteur tient dans le fil ; au-
/// delà, qui crée et supprime sans fin ne se prive pas de sets : le plus petit
/// numéro libre resert.
static uint32 armory_next_set_no( uint32 user_id ){
	if( Sql_Query( mmysql_handle,
			"INSERT INTO `armory_account` (`user_id`, `last_set_no`) VALUES ('%u', LAST_INSERT_ID(1)) "
			"ON DUPLICATE KEY UPDATE `last_set_no` = LAST_INSERT_ID(LEAST(`last_set_no` + 1, '%u'))",
			user_id, static_cast<uint32>( UINT16_MAX ) + 1 ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return 0;
	}

	const uint32 set_no = static_cast<uint32>( Sql_LastInsertId( mmysql_handle ) );

	return set_no <= UINT16_MAX ? set_no : armory_free_set_no( user_id );
}

/**
 * Écrit un set neuf et ses places, en UNE transaction : le set avec toutes
 * ses places, ou rien. Seules ses requêtes passent sur la connexion entre
 * l'ouverture et la fin de la transaction ; le journal du geste attend la fin
 * du geste (c_armory_log_scope).
 *
 * Le plafond `max_sets` se juge dans la requête qui écrit le set. Cette garde
 * tient en REPEATABLE READ, le défaut de MariaDB que le map-server ne change
 * pas : le compte d'un INSERT ... SELECT y pose des verrous partagés sur les
 * sets du compte, et deux écritures concurrentes s'attendent. En READ
 * COMMITTED, ce compte se lirait sans verrou : deux map-servers pourraient
 * dépasser le plafond d'un set chacun.
 *
 * La connexion se rétablit seule (MYSQL_OPT_RECONNECT), mais le client SQL
 * ne se reconnecte pas en silence pendant une transaction ouverte : la
 * requête interrompue échoue, et c'est ce qui garde le set, ses places et la
 * validation sur une même connexion. Le témoin de session couvre ce qui
 * précède l'ouverture : une reconnexion à START TRANSACTION perd le témoin
 * posé juste avant, et une écriture qui l'exige n'entre pas. Il est levé en
 * sortie, quelle que soit l'issue.
 *
 * @param places la place et le numéro de pièce de chaque place tenue
 * @return ARMORY_OK, ARMORY_SETS_FULL ou ARMORY_FAIL ; un refus ne laisse ni
 *   le set ni ses places en base
 */
static e_armory_result armory_set_write( uint32 user_id, uint32 set_no, const char* name, uint8 kind, uint32 job, uint8 color, uint32 max_sets,
	const std::vector<std::pair<uint8, uint32>>& places ){
	char escaped_name[ARMORY_SET_NAME_LENGTH * 2 + 1];

	Sql_EscapeStringLen( mmysql_handle, escaped_name, name, strlen( name ) );

	char token[64];

	safesnprintf( token, sizeof( token ), "%u.%u.%u", user_id, set_no, static_cast<uint32>( gettick() ) );

	// Le témoin se lève après tout le reste, ROLLBACK et relecture comprises.
	struct s_witness_reset {
		~s_witness_reset(){
			if( Sql_QueryStr( mmysql_handle, "SET @armory_set_write = NULL" ) != SQL_SUCCESS ){
				Sql_ShowDebug( mmysql_handle );
			}
		}
	} witness_reset;

	if( Sql_Query( mmysql_handle, "SET @armory_set_write = '%s'", token ) != SQL_SUCCESS ||
		Sql_QueryStr( mmysql_handle, "START TRANSACTION" ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return ARMORY_FAIL;
	}

	auto rollback = []( e_armory_result result ){
		if( Sql_QueryStr( mmysql_handle, "ROLLBACK" ) != SQL_SUCCESS ){
			Sql_ShowDebug( mmysql_handle );
		}

		return result;
	};

	if( Sql_Query( mmysql_handle,
			"INSERT INTO `armory_set` (`user_id`,`set_no`,`name`,`kind`,`sort_order`,`job`,`color`,`locked`) "
			"SELECT '%u','%u','%s','%u','%u','%u','%u','0' FROM DUAL WHERE (SELECT COUNT(*) FROM `armory_set` WHERE `user_id`='%u') < '%u' "
			"AND @armory_set_write = '%s'",
			user_id, set_no, escaped_name, static_cast<uint32>( kind ), set_no, job, static_cast<uint32>( color ), user_id, max_sets, token ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return rollback( ARMORY_FAIL );
	}

	if( Sql_NumRowsAffected( mmysql_handle ) == 0 ){
		// Le plafond, ou une connexion neuve qui n'a pas le témoin.
		uint32 witnessed = 0;
		char query[128];

		safesnprintf( query, sizeof( query ), "SELECT @armory_set_write = '%s'", token );

		if( Sql_QueryStr( mmysql_handle, query ) == SQL_SUCCESS ){
			char* data = nullptr;

			if( Sql_NextRow( mmysql_handle ) == SQL_SUCCESS && Sql_GetData( mmysql_handle, 0, &data, nullptr ) == SQL_SUCCESS && data != nullptr ){
				witnessed = static_cast<uint32>( strtoul( data, nullptr, 10 ) );
			}

			Sql_FreeResult( mmysql_handle );
		}else{
			Sql_ShowDebug( mmysql_handle );
		}

		return rollback( witnessed == 1 ? ARMORY_SETS_FULL : ARMORY_FAIL );
	}

	if( !places.empty() ){
		StringBuf buf;

		StringBuf_Init( &buf );
		StringBuf_AppendStr( &buf, "INSERT INTO `armory_set_slot` (`user_id`,`set_no`,`slot`,`piece_no`) "
			"SELECT `v`.`user_id`,`v`.`set_no`,`v`.`slot`,`v`.`piece_no` FROM (" );

		for( size_t i = 0; i < places.size(); i++ ){
			StringBuf_Printf( &buf, "%sSELECT '%u' AS `user_id`,'%u' AS `set_no`,'%u' AS `slot`,'%u' AS `piece_no`",
				i == 0 ? "" : " UNION ALL ", user_id, set_no, static_cast<uint32>( places[i].first ), places[i].second );
		}

		StringBuf_Printf( &buf, ") AS `v` WHERE @armory_set_write = '%s'", token );

		if( Sql_QueryStr( mmysql_handle, StringBuf_Value( &buf ) ) != SQL_SUCCESS ){
			Sql_ShowDebug( mmysql_handle );
			return rollback( ARMORY_FAIL );
		}

		if( Sql_NumRowsAffected( mmysql_handle ) != static_cast<uint64>( places.size() ) ){
			ShowWarning( "armory_set_write: set %u of user %u lost its transaction before its places were written (reconnection) - nothing is kept.\n", set_no, user_id );
			return rollback( ARMORY_FAIL );
		}
	}

	if( Sql_QueryStr( mmysql_handle, "COMMIT" ) == SQL_SUCCESS ){
		return ARMORY_OK;
	}

	// La validation a pu passer sans que sa réponse revienne : la base dit ce
	// qu'il en est. Le set et ses places sont validés ensemble ou pas du tout.
	Sql_ShowDebug( mmysql_handle );
	rollback( ARMORY_FAIL );

	s_armory_set now;

	switch( armory_set_read_one( user_id, static_cast<uint16>( set_no ), now ) ){
		case ARMORY_OK:
			ShowWarning( "armory_set_write: the commit of set %u of user %u reported an error but took place.\n", set_no, user_id );
			return ARMORY_OK;
		case ARMORY_NO_SET:
			return ARMORY_FAIL;
		default:
			ShowError( "armory_set_write: UNKNOWN STATE for set %u of user %u: the commit failed and the set could not be read back. Check `armory_set` and `armory_set_slot` by hand.\n",
				set_no, user_id );
			return ARMORY_FAIL;
	}
}

/// Une pièce qu'un set cite, à la place la plus basse où il la cite.
struct s_armory_set_member {
	uint8 slot;
	s_armory_piece row;
	bool acted;   ///< le geste l'a déplacée ou habillée
	bool skipped; ///< le geste la laisse où elle est
	bool taken;   ///< le geste l'a sortie de l'armurerie
};

/**
 * Lit la ligne de chaque pièce que le set cite, une fois par pièce, dans
 * l'ordre des places.
 *
 * @param missing reçoit le nombre de places dont la ligne n'existe plus
 * @return faux si la base échoue : le geste ne doit rien déplacer
 */
static bool armory_set_members( uint32 user_id, const s_armory_set& set, std::vector<s_armory_set_member>& members, uint16& missing ){
	members.clear();
	missing = 0;

	std::vector<uint32> piece_nos;

	for( uint8 slot = 0; slot < ARMORY_SET_SLOTS; slot++ ){
		const uint32 piece_no = set.pieces[slot];

		if( piece_no != 0 && std::find( set.pieces, set.pieces + slot, piece_no ) == set.pieces + slot ){
			piece_nos.push_back( piece_no );
		}
	}

	// UNE requête pour toutes les pièces du set.
	std::unordered_map<uint32, s_armory_piece> rows;

	if( !armory_select_many( user_id, piece_nos, rows ) ){
		return false;
	}

	for( uint8 slot = 0; slot < ARMORY_SET_SLOTS; slot++ ){
		const uint32 piece_no = set.pieces[slot];

		if( piece_no == 0 || std::find( set.pieces, set.pieces + slot, piece_no ) != set.pieces + slot ){
			continue;
		}

		const auto found = rows.find( piece_no );

		if( found == rows.end() ){
			missing++;
			continue;
		}

		s_armory_set_member member = {};

		member.slot = slot;
		member.row = found->second;
		members.push_back( member );
	}

	return true;
}

/// Note une ligne que le geste a touchée, une fois.
static void armory_touch( std::vector<uint32>& touched, uint32 piece_no ){
	if( piece_no != 0 && std::find( touched.begin(), touched.end(), piece_no ) == touched.end() ){
		touched.push_back( piece_no );
	}
}

/// Relit en base les lignes que le geste a touchées : ce qu'elles sont
/// devenues, pour la session, est ce que le client doit apprendre.
static void armory_collect_changes( const map_session_data* sd, const std::vector<uint32>& touched, s_armory_set_changes& changes ){
	const uint32 user_id = sd->status.user_id;
	std::unordered_map<uint32, s_armory_piece> rows;

	if( !armory_select_many( user_id, touched, rows ) ){
		ShowWarning( "armory: %d piece(s) of user %u were moved but could not be read back; the client keeps their old state until it reopens.\n",
			static_cast<int32>( touched.size() ), user_id );
		return;
	}

	for( const uint32 piece_no : touched ){
		const auto found = rows.find( piece_no );

		if( found != rows.end() ){
			armory_view( sd, found->second );
			changes.pieces.push_back( found->second );
		}else{
			changes.gone.push_back( piece_no );
		}
	}
}

/// L'en-tête d'un geste d'ensemble sur un set : ce qu'il a déplacé et laissé.
/// Un geste qui n'a rien déplacé n'est pas un mouvement.
static void armory_log_set_header( map_session_data* sd, e_armory_log_action action, const s_armory_set_changes& changes, int32 detail = 0 ){
	if( changes.moved == 0 && armory_journal.rows.empty() ){
		return;
	}

	s_armory_log_line line( action );

	line.amount = changes.moved;
	line.amount_left = changes.left;
	line.detail = detail;
	line.first = true;
	armory_log_push( sd, line );
}

/// La ligne d'une pièce sortie est partie : plus aucun set ne la cite.
static void armory_log_dropped( map_session_data* sd, uint32 piece_no ){
	s_armory_log_line line( ARMORY_LOG_ROW_DROPPED );

	line.piece_no = piece_no;
	armory_log_push( sd, line );
}

/// Les pièces rangées de `taken` tiennent-elles dans le sac, toutes ensemble ?
/// ARMORY_OK, ARMORY_OVERWEIGHT ou ARMORY_INVENTORY_FULL.
static e_armory_result armory_bag_room( map_session_data* sd, const std::vector<const item_data*>& taken ){
	int64 weight = sd->weight;
	s_inventory_room room;

	for( const item_data* id : taken ){
		weight += id->weight;
		room.add( id, 1 );
	}

	if( weight > sd->max_weight ){
		return ARMORY_OVERWEIGHT;
	}

	return room.fits( sd ) ? ARMORY_OK : ARMORY_INVENTORY_FULL;
}

/**
 * Donne une ligne aux pièces de ces places du sac SANS les déplacer : chaque
 * pièce reste où elle est, et sa ligne naît « sortie », tenue par la session.
 * Une ligne sortie ne vaut pas objet : en créer une ne duplique rien. Une pièce
 * qui a déjà sa ligne sortie la garde, et la ligne suit qui porte la pièce.
 *
 * D'UN LOT : une lecture pour toutes les pièces, puis un numéro et une
 * écriture pour toutes les lignes neuves. Les refus sont ceux du dépôt : ce
 * qui ne peut pas entrer à l'armurerie ne peut pas non plus y avoir de ligne.
 *
 * @param piece_nos reçoit, par rang, le numéro de la ligne de chaque place ;
 *   0 : la pièce n'a pas de ligne, l'armurerie la refuse
 * @param created_rows reçoit les numéros des lignes nées
 * @param created_items reçoit l'objet de chaque ligne née, au même rang
 * @return ARMORY_OK ; ARMORY_FULL, ARMORY_COSTUMES_FULL ou ARMORY_FAIL, et
 *   alors aucune ligne n'est née : la photographie est d'un bloc, une famille
 *   pleine la refuse entière
 */
static e_armory_result armory_register_out( map_session_data* sd, const std::vector<int16>& places, std::vector<uint32>& piece_nos,
	std::vector<uint32>& created_rows, std::vector<struct item>& created_items ){
	piece_nos.assign( places.size(), 0 );
	created_rows.clear();
	created_items.clear();

	const uint32 user_id = sd->status.user_id;
	std::vector<size_t> accepted; // les rangs de `places` que l'armurerie accepte
	std::vector<uint64> unique_ids;

	for( size_t i = 0; i < places.size(); i++ ){
		const int16 inv_index = places[i];

		if( armory_check_item( sd, inv_index ) != ARMORY_OK ){
			continue;
		}

		accepted.push_back( i );
		unique_ids.push_back( sd->inventory.u.items_inventory[inv_index].unique_id );
	}

	if( accepted.empty() ){
		return ARMORY_OK;
	}

	// UNE lecture : les comptes des deux familles, et la ligne de chaque exemplaire.
	s_armory_counts counts;
	std::unordered_map<uint64, s_armory_piece> rows;

	if( !armory_lookup( user_id, unique_ids, counts, rows ) ){
		return ARMORY_FAIL;
	}

	std::vector<size_t> fresh;              // les rangs de `places` sans ligne
	std::vector<struct item> fresh_items;
	uint32 fresh_per_family[ARMORY_FAMILY_COUNT] = {};
	std::vector<uint32> reheld;             // les lignes sorties chez un autre
	std::vector<const struct item*> reheld_items;
	std::unordered_set<uint64> seen;

	for( const size_t i : accepted ){
		const struct item& it = sd->inventory.u.items_inventory[places[i]];
		const auto found = rows.find( it.unique_id );

		if( !seen.insert( it.unique_id ).second ){
			// Deux pièces portées du même identifiant : la seconde n'a pas de ligne.
			continue;
		}

		if( found == rows.end() ){
			fresh.push_back( i );
			fresh_items.push_back( it );
			fresh_per_family[armory_family_of( it.nameid )]++;
			continue;
		}

		const s_armory_piece& row = found->second;

		if( !armory_is_returnable( sd, row ) ){
			// L'identifiant d'une ligne à trancher, sur un autre objet : il
			// reste hors du set, sans alerte.
			if( armory_note_held_twin( sd, row, it ) ){
				continue;
			}

			// Rangée, ou en transit chez un autre, ET dans ce sac : le même
			// exemplaire à deux endroits.
			ShowWarning( "armory_register_out: DUPLICATE unique_id %" PRIu64 " (item %u): piece %u of user %u is stored AND worn by char %u - left out of the set.\n",
				it.unique_id, it.nameid, row.piece_no, user_id, sd->status.char_id );
			armory_log_stored_and_held( sd, row, ARMORY_HELD_BAG );
			continue;
		}

		// Sortie chez un autre : la pièce a changé de mains hors de l'armurerie,
		// par un coffre commun. Sa ligne suit qui la porte.
		if( row.holder_account != sd->status.account_id || row.holder_char != sd->status.char_id ){
			reheld.push_back( row.piece_no );
			reheld_items.push_back( &it );
		}

		piece_nos[i] = row.piece_no;
	}

	const e_armory_result ceiling = armory_ceiling_verdict( counts, fresh_per_family );

	if( ceiling != ARMORY_OK ){
		return ceiling;
	}

	// Les lignes qui changent de porteur : UNE écriture pour toutes.
	if( !reheld.empty() ){
		StringBuf buf;

		StringBuf_Init( &buf );
		StringBuf_Printf( &buf, "UPDATE `armory_piece` SET `holder_account`='%u',`holder_char`='%u' WHERE `user_id`='%u' AND `state`='%u' AND `piece_no` IN (",
			sd->status.account_id, sd->status.char_id, user_id, static_cast<uint32>( ARMORY_PIECE_OUT ) );

		for( size_t i = 0; i < reheld.size(); i++ ){
			StringBuf_Printf( &buf, "%s'%u'", i == 0 ? "" : ",", reheld[i] );
		}

		StringBuf_AppendStr( &buf, ")" );

		if( Sql_QueryStr( mmysql_handle, StringBuf_Value( &buf ) ) != SQL_SUCCESS ){
			Sql_ShowDebug( mmysql_handle );
		}else{
			std::unordered_map<uint32, s_armory_piece> now;
			const bool all = Sql_NumRowsAffected( mmysql_handle ) == reheld.size();

			// Moins de lignes touchées que visées : chacune se relit.
			if( all || armory_select_many( user_id, reheld, now ) ){
				for( size_t i = 0; i < reheld.size(); i++ ){
					const auto row = now.find( reheld[i] );

					if( all || ( row != now.end() && row->second.state == ARMORY_PIECE_OUT && row->second.holder_char == sd->status.char_id ) ){
						// `detail` 1 : la ligne existait, elle a changé de porteur.
						armory_log_piece( sd, ARMORY_LOG_REGISTERED, reheld[i], *reheld_items[i], 1 );
					}
				}
			}
		}
	}

	if( fresh.empty() ){
		return ARMORY_OK;
	}

	// Les lignes neuves : leurs numéros d'une requête, elles-mêmes d'une autre.
	const uint32 fresh_count = static_cast<uint32>( fresh.size() );
	const uint32 first_no = armory_next_piece_no( user_id, fresh_count );

	if( first_no == 0 ){
		return ARMORY_FAIL;
	}

	std::vector<bool> written;
	const bool known = armory_insert_batch( sd, ARMORY_PIECE_OUT, fresh_items, first_no, written );
	const size_t entered = static_cast<size_t>( std::count( written.begin(), written.end(), true ) );

	if( !known || entered != fresh.size() ){
		// Tout ou rien : un set photographié à moitié n'est pas ce qui a été
		// demandé. Les lignes entrées, qu'aucun set ne cite, repartent.
		std::vector<uint32> numbers;
		std::vector<uint32> gone;

		for( uint32 i = 0; i < fresh_count; i++ ){
			numbers.push_back( first_no + i );
		}

		armory_drop_unlisted_rows( user_id, numbers, gone );

		// Le lot entre entier ou pas du tout sous les plafonds : seul un lot
		// dont aucune ligne n'est entrée a pu buter sur l'un d'eux, que les
		// comptes relus nomment.
		s_armory_counts counts_now;
		std::unordered_map<uint64, s_armory_piece> rows_now;

		if( !known || entered != 0 || !armory_lookup( user_id, {}, counts_now, rows_now ) ){
			return ARMORY_FAIL;
		}

		const e_armory_result ceiling_now = armory_ceiling_verdict( counts_now, fresh_per_family );

		return ceiling_now != ARMORY_OK ? ceiling_now : ARMORY_FAIL;
	}

	for( uint32 i = 0; i < fresh_count; i++ ){
		piece_nos[fresh[i]] = first_no + i;
		created_rows.push_back( first_no + i );
		created_items.push_back( fresh_items[i] );
	}

	return ARMORY_OK;
}

e_armory_result armory_set_create( map_session_data* sd, const char* raw_name, size_t raw_name_len, uint8 kind, bool from_worn, s_armory_set& set, s_armory_set_changes& changes ){
	nullpo_retr( ARMORY_FAIL, sd );

	set = {};
	changes = {};

	c_armory_log_scope scope;
	const e_armory_result check = armory_gate( sd );

	if( check != ARMORY_OK ){
		return check;
	}

	char name[ARMORY_SET_NAME_LENGTH + 1];

	if( !armory_set_clean_name( raw_name, raw_name_len, name ) ){
		return ARMORY_BAD_NAME;
	}

	if( kind != ARMORY_SET_GENERAL && kind != ARMORY_SET_COSTUME ){
		return ARMORY_FAIL;
	}

	const uint32 user_id = sd->status.user_id;
	const uint32 max_sets = static_cast<uint32>( battle_config.armory_max_sets );
	uint32 count = 0;

	if( !armory_set_count( user_id, count ) ){
		return ARMORY_FAIL;
	}

	if( count >= max_sets ){
		return ARMORY_SETS_FULL;
	}

	// La photographie d'abord : chaque pièce portée reçoit sa ligne avant que
	// le set existe. Si le plafond d'une famille l'arrête, aucune ligne ne naît
	// et aucun set n'est créé.
	std::vector<std::pair<uint8, uint32>> placed; // place du set, numéro de la pièce
	std::vector<uint32> created_rows;
	std::vector<struct item> created_items; // l'objet de chaque ligne née, au même rang
	std::vector<uint32> touched;

	// Le set ne naît pas : les lignes nées pour lui, que rien ne cite, repartent.
	auto undo = [&](){
		std::vector<uint32> gone;

		armory_drop_unlisted_rows( user_id, created_rows, gone );
	};

	if( from_worn ){
		std::vector<int16> worn_places; // une pièce qui tient deux places n'en reçoit qu'une
		std::vector<uint8> worn_slots;
		// Un set Costume ne photographie que l'étage Costume.
		const uint8 first_slot = kind == ARMORY_SET_COSTUME ? ARMORY_SET_PLACES : 0;

		for( uint8 slot = first_slot; slot < ARMORY_SET_SLOTS; slot++ ){
			const uint32 bit = armory_slot_bit( slot );
			int16 inv_index = -1;

			for( int32 i = 0; bit != 0 && i < EQI_MAX; i++ ){
				if( equip_bitmask[i] == bit ){
					inv_index = sd->equip_index[i];
					break;
				}
			}

			if( inv_index < 0 || inv_index >= MAX_INVENTORY || sd->inventory.u.items_inventory[inv_index].equip == 0 ||
				std::find( worn_places.begin(), worn_places.end(), inv_index ) != worn_places.end() ){
				continue;
			}

			worn_places.push_back( inv_index );
			worn_slots.push_back( slot );
		}

		std::vector<uint32> piece_nos;
		const e_armory_result registered = armory_register_out( sd, worn_places, piece_nos, created_rows, created_items );

		if( registered != ARMORY_OK ){
			return registered;
		}

		for( size_t i = 0; i < worn_places.size(); i++ ){
			if( piece_nos[i] == 0 ){
				// Ce que l'armurerie refuse n'entre pas dans le set.
				changes.left++;
				continue;
			}

			placed.emplace_back( worn_slots[i], piece_nos[i] );
			armory_touch( touched, piece_nos[i] );
		}
	}

	const uint32 set_no = armory_next_set_no( user_id );

	if( set_no == 0 || set_no > UINT16_MAX ){
		undo();
		return ARMORY_FAIL;
	}

	// Un set photographié à l'étage Général est fait pour le job qui le porte.
	const uint32 job = ( from_worn && kind == ARMORY_SET_GENERAL ) ? static_cast<uint32>( sd->status.class_ ) : ARMORY_SET_NO_JOB;

	// Le set et ses places d'une transaction : un set photographié sans ses
	// places n'est pas ce qui a été demandé.
	const e_armory_result written = armory_set_write( user_id, set_no, name, kind, job, 0, max_sets, placed );

	if( written != ARMORY_OK ){
		undo();
		return written;
	}

	changes.moved = static_cast<uint16>( placed.size() );
	armory_collect_changes( sd, touched, changes );

	// Le set existe : il s'écrit, avec chaque ligne que la photographie a fait naître.
	{
		s_armory_log_line line( ARMORY_LOG_SET_CREATE );

		line.set_no = static_cast<uint16>( set_no );
		line.set_name = name;
		line.detail = static_cast<int32>( kind ) + ( from_worn ? 256 : 0 );
		line.amount = changes.moved;
		line.amount_left = changes.left;
		line.first = true;
		armory_log_push( sd, line );
		armory_log_context( ARMORY_LOG_SET_CREATE, static_cast<uint16>( set_no ), name );

		for( size_t i = 0; i < created_rows.size(); i++ ){
			armory_log_piece( sd, ARMORY_LOG_REGISTERED, created_rows[i], created_items[i] );
		}
	}

	if( armory_set_read_one( user_id, static_cast<uint16>( set_no ), set ) != ARMORY_OK ){
		// Le set existe ; seule sa relecture a échoué. La copie porte ce qui
		// vient d'être écrit.
		set = {};
		set.set_no = static_cast<uint16>( set_no );
		set.kind = kind;
		set.order = static_cast<uint16>( set_no );
		set.job = static_cast<uint16>( job );
		safestrncpy( set.name, name, sizeof( set.name ) );

		for( const auto& place : placed ){
			set.pieces[place.first] = place.second;
		}
	}

	return ARMORY_OK;
}

e_armory_result armory_set_rename( map_session_data* sd, uint16 set_no, const char* raw_name, size_t raw_name_len, s_armory_set& set ){
	nullpo_retr( ARMORY_FAIL, sd );

	set = {};

	c_armory_log_scope scope;
	e_armory_result check = armory_gate( sd );

	if( check != ARMORY_OK ){
		return check;
	}

	char name[ARMORY_SET_NAME_LENGTH + 1];

	if( !armory_set_clean_name( raw_name, raw_name_len, name ) ){
		return ARMORY_BAD_NAME;
	}

	const uint32 user_id = sd->status.user_id;

	check = armory_set_read_one( user_id, set_no, set );

	if( check != ARMORY_OK ){
		return check;
	}

	if( set.locked ){
		return ARMORY_SET_LOCKED;
	}

	char escaped_name[ARMORY_SET_NAME_LENGTH * 2 + 1];

	Sql_EscapeStringLen( mmysql_handle, escaped_name, name, strlen( name ) );

	if( Sql_Query( mmysql_handle, "UPDATE `armory_set` SET `name`='%s' WHERE `user_id`='%u' AND `set_no`='%u'",
			escaped_name, user_id, static_cast<uint32>( set_no ) ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return ARMORY_FAIL;
	}

	if( strcmp( set.name, name ) != 0 ){
		s_armory_log_line line( ARMORY_LOG_SET_RENAME );

		line.set_no = set_no;
		line.set_name = name;
		line.set_name_was = set.name;
		armory_log_push( sd, line );
	}

	safestrncpy( set.name, name, sizeof( set.name ) );

	return ARMORY_OK;
}

e_armory_result armory_set_delete( map_session_data* sd, uint16 set_no, s_armory_set_changes& changes ){
	nullpo_retr( ARMORY_FAIL, sd );

	changes = {};

	c_armory_log_scope scope;
	e_armory_result check = armory_gate( sd );

	if( check != ARMORY_OK ){
		return check;
	}

	const uint32 user_id = sd->status.user_id;
	s_armory_set set;

	check = armory_set_read_one( user_id, set_no, set );

	if( check != ARMORY_OK ){
		return check;
	}

	if( set.locked ){
		return ARMORY_SET_LOCKED;
	}

	armory_log_context( ARMORY_LOG_SET_DELETE, set_no, set.name );

	// UNE requête pour le set et ses places : il part entier ou il reste
	// entier, jamais des places sans set ni un set vidé de ses places.
	if( Sql_Query( mmysql_handle,
			"DELETE `s`, `p` FROM `armory_set` AS `s` LEFT JOIN `armory_set_slot` AS `p` ON `p`.`user_id` = `s`.`user_id` AND `p`.`set_no` = `s`.`set_no` "
			"WHERE `s`.`user_id`='%u' AND `s`.`set_no`='%u'", user_id, static_cast<uint32>( set_no ) ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );

		// La requête a pu être validée et sa réponse perdue : le set se relit.
		s_armory_set now;

		switch( armory_set_read_one( user_id, set_no, now ) ){
			case ARMORY_NO_SET:
				ShowWarning( "armory_set_delete: the delete of set %u of user %u reported an error but took place; the deletion goes on.\n", static_cast<uint32>( set_no ), user_id );
				break;
			case ARMORY_OK:
				// Rien n'a bougé : un refus sans suite.
				return ARMORY_FAIL;
			default: {
				ShowError( "armory_set_delete: UNKNOWN STATE for set %u of user %u (account %u, char %u): the delete failed and the set could not be read back. Check `armory_set` and `armory_set_slot` by hand.\n",
					static_cast<uint32>( set_no ), user_id, sd->status.account_id, sd->status.char_id );

				s_armory_log_line line( ARMORY_LOG_UNKNOWN_STATE );

				line.detail = ARMORY_LOG_SET_DELETE;
				armory_log_push( sd, line );
				return ARMORY_FAIL;
			}
		}
	}

	armory_log_push( sd, s_armory_log_line( ARMORY_LOG_SET_DELETE ) );

	// Aucune pièce ne disparaît. Une pièce SORTIE que ce set était seul à citer
	// n'a plus de raison de garder sa ligne : UNE requête pour toutes.
	std::vector<uint32> cited;

	for( uint8 slot = 0; slot < ARMORY_SET_SLOTS; slot++ ){
		const uint32 piece_no = set.pieces[slot];

		if( piece_no != 0 && std::find( set.pieces, set.pieces + slot, piece_no ) == set.pieces + slot ){
			cited.push_back( piece_no );
		}
	}

	armory_drop_unlisted_rows( user_id, cited, changes.gone );

	for( const uint32 piece_no : changes.gone ){
		armory_log_dropped( sd, piece_no );
	}

	return ARMORY_OK;
}

e_armory_result armory_set_place( map_session_data* sd, uint16 set_no, uint8 slot, uint32 piece_no, s_armory_set& set, s_armory_set_changes& changes ){
	nullpo_retr( ARMORY_FAIL, sd );

	set = {};
	changes = {};

	c_armory_log_scope scope;
	e_armory_result check = armory_gate( sd );

	if( check != ARMORY_OK ){
		return check;
	}

	const uint32 bit = armory_slot_bit( slot );

	if( bit == 0 ){
		return ARMORY_BAD_PLACE;
	}

	const uint32 user_id = sd->status.user_id;

	check = armory_set_read_one( user_id, set_no, set );

	if( check != ARMORY_OK ){
		return check;
	}

	if( set.locked ){
		return ARMORY_SET_LOCKED;
	}

	const uint32 old_piece_no = set.pieces[slot];

	if( old_piece_no == piece_no ){
		return ARMORY_OK;
	}

	// Un set Costume n'a que l'étage Costume, comme sa photographie.
	if( piece_no != 0 && set.kind == ARMORY_SET_COSTUME && slot / ARMORY_SET_PLACES != ARMORY_SET_COSTUME ){
		return ARMORY_BAD_PLACE;
	}

	armory_log_context( piece_no != 0 ? ARMORY_LOG_SET_PLACE : ARMORY_LOG_SET_CLEAR, set_no, set.name );

	s_armory_log_line line( piece_no != 0 ? ARMORY_LOG_SET_PLACE : ARMORY_LOG_SET_CLEAR );
	s_armory_piece row = {};

	line.slot = slot;

	if( piece_no != 0 ){
		// La pièce se relit en base : le numéro ne désigne qu'une ligne de CE
		// compte Moonlight, rangée ou sortie.
		bool cited = false;

		switch( armory_select_one( user_id, "piece_no", piece_no, row, &cited ) ){
			case ARMORY_READ_FOUND:
				break;
			case ARMORY_READ_NONE:
				return ARMORY_NO_PIECE;
			default:
				return ARMORY_FAIL;
		}

		// Reprise hors de tout set : sa ligne part dès que son transit se lève,
		// et le retrait l'a déjà dite partie. Ce numéro ne désigne plus rien.
		if( ( row.state == ARMORY_PIECE_LEAVING || row.state == ARMORY_PIECE_HELD_LEAVING ) && !cited ){
			return ARMORY_NO_PIECE;
		}

		const std::shared_ptr<item_data> id = item_db.find( row.item.nameid );

		if( id == nullptr ){
			return ARMORY_ITEM_GONE;
		}

		// La fiche de l'objet, pas le personnage : un set sert à tous les
		// personnages du compte. Une arme d'une main va aussi à la main gauche :
		// un personnage ambidextre l'y porte, et la photographie l'y trouve.
		uint32 places = id->equip;

		if( id->type == IT_WEAPON && ( places & EQP_ARMS ) == EQP_HAND_R ){
			places |= EQP_HAND_L;
		}

		if( ( places & bit ) == 0 ){
			return ARMORY_BAD_PLACE;
		}

		// Une pièce tient une place par set, et la requête n'écrit que si le
		// set et la pièce existent encore.
		bool placed = true;

		if( Sql_Query( mmysql_handle, "DELETE FROM `armory_set_slot` WHERE `user_id`='%u' AND `set_no`='%u' AND `piece_no`='%u'",
				user_id, static_cast<uint32>( set_no ), piece_no ) != SQL_SUCCESS ||
			Sql_Query( mmysql_handle,
				"REPLACE INTO `armory_set_slot` (`user_id`,`set_no`,`slot`,`piece_no`) SELECT '%u','%u','%u','%u' FROM DUAL "
				"WHERE EXISTS (SELECT 1 FROM `armory_set` WHERE `user_id`='%u' AND `set_no`='%u') "
				"AND EXISTS (SELECT 1 FROM `armory_piece` WHERE `user_id`='%u' AND `piece_no`='%u')",
				user_id, static_cast<uint32>( set_no ), static_cast<uint32>( slot ), piece_no,
				user_id, static_cast<uint32>( set_no ), user_id, piece_no ) != SQL_SUCCESS ){
			Sql_ShowDebug( mmysql_handle );
			placed = false;
		}else if( Sql_NumRowsAffected( mmysql_handle ) == 0 ){
			// Le set ou la pièce a disparu entre la lecture et l'écriture.
			placed = false;
		}

		if( !placed ){
			// La pièce a pu perdre la place qu'elle tenait dans ce set sans
			// gagner l'autre : sortie et citée par plus rien, sa ligne part.
			if( armory_drop_unlisted_row( user_id, piece_no ) ){
				changes.gone.push_back( piece_no );
				armory_log_dropped( sd, piece_no );
			}

			return ARMORY_FAIL;
		}

		// La pièce tenait une autre place de ce set : elle l'a quittée.
		for( uint8 other = 0; other < ARMORY_SET_SLOTS; other++ ){
			if( other != slot && set.pieces[other] == piece_no ){
				s_armory_log_line cleared( ARMORY_LOG_SET_CLEAR );

				cleared.slot = other;
				cleared.piece_no = piece_no;
				cleared.item = &row.item;
				armory_log_push( sd, cleared );
			}
		}

		line.piece_no = piece_no;
		line.item = &row.item;
		line.detail = static_cast<int32>( old_piece_no );
	}else{
		if( Sql_Query( mmysql_handle, "DELETE FROM `armory_set_slot` WHERE `user_id`='%u' AND `set_no`='%u' AND `slot`='%u'",
				user_id, static_cast<uint32>( set_no ), static_cast<uint32>( slot ) ) != SQL_SUCCESS ){
			Sql_ShowDebug( mmysql_handle );
			return ARMORY_FAIL;
		}

		line.piece_no = old_piece_no;
	}

	armory_log_push( sd, line );

	// La pièce qui tenait la place n'est peut-être plus citée par aucun set.
	if( old_piece_no != 0 && armory_drop_unlisted_row( user_id, old_piece_no ) ){
		changes.gone.push_back( old_piece_no );
		armory_log_dropped( sd, old_piece_no );
	}

	// Le set se relit : c'est la base qui dit ce qu'il est devenu.
	if( armory_set_read_one( user_id, set_no, set ) != ARMORY_OK ){
		return ARMORY_FAIL;
	}

	return ARMORY_OK;
}

e_armory_result armory_set_take( map_session_data* sd, uint16 set_no, s_armory_set_changes& changes ){
	nullpo_retr( ARMORY_FAIL, sd );

	changes = {};

	c_armory_log_scope scope;
	e_armory_result check = armory_gate( sd );

	if( check != ARMORY_OK ){
		return check;
	}

	const uint32 user_id = sd->status.user_id;
	s_armory_set set;

	check = armory_set_read_one( user_id, set_no, set );

	if( check != ARMORY_OK ){
		return check;
	}

	std::vector<s_armory_set_member> members;

	if( !armory_set_members( user_id, set, members, changes.left ) ){
		changes = {};
		return ARMORY_FAIL;
	}

	std::vector<const item_data*> taken;

	for( s_armory_set_member& member : members ){
		if( !armory_is_takeable( sd, member.row ) ){
			// Déjà sortie : sur la session, ou ailleurs.
			member.skipped = true;

			if( armory_find_in_bag( sd, member.row.item.unique_id ) < 0 ){
				changes.left++;
			}

			continue;
		}

		const std::shared_ptr<item_data> id = item_db.find( member.row.item.nameid );

		if( id == nullptr ){
			member.skipped = true;
			changes.left++;
			continue;
		}

		taken.push_back( id.get() );
	}

	// D'UN BLOC : toutes les pièces rangées tiennent dans le sac, ou aucune
	// ne sort.
	check = armory_bag_room( sd, taken );

	if( check != ARMORY_OK ){
		changes = {};
		return check;
	}

	armory_log_context( ARMORY_LOG_SET_TAKE, set_no, set.name );

	std::vector<uint32> touched;

	for( const s_armory_set_member& member : members ){
		if( member.skipped ){
			continue;
		}

		// La ligne vient d'être lue, et le set la cite : elle reste.
		const e_armory_result withdrawn = armory_withdraw_one( sd, member.row.piece_no, &member.row, true, nullptr, nullptr );

		if( withdrawn != ARMORY_OK ){
			ShowWarning( "armory_set_take: piece %u of set %u of user %u stayed in the armory (%s).\n",
				member.row.piece_no, static_cast<uint32>( set_no ), user_id, armory_result_name( withdrawn ) );
			changes.left++;
			continue;
		}

		changes.moved++;
		armory_touch( touched, member.row.piece_no );
	}

	if( changes.moved != 0 ){
		armory_save_inventory( sd );
	}

	armory_log_set_header( sd, ARMORY_LOG_SET_TAKE, changes );
	armory_collect_changes( sd, touched, changes );

	return ARMORY_OK;
}

e_armory_result armory_set_wear( map_session_data* sd, uint16 set_no, bool store_replaced, s_armory_set_changes& changes ){
	nullpo_retr( ARMORY_FAIL, sd );

	changes = {};

	c_armory_log_scope scope;
	e_armory_result check = armory_gate( sd );

	if( check != ARMORY_OK ){
		return check;
	}

	// D'emblée : un personnage qui ne peut ni enfiler ni retirer ne sort rien
	// de l'armurerie, et ne fait rien ranger de ce qu'il porte.
	if( armory_wear_locked( sd ) ){
		return ARMORY_EQUIP_LOCKED;
	}

	const uint32 user_id = sd->status.user_id;
	s_armory_set set;

	check = armory_set_read_one( user_id, set_no, set );

	if( check != ARMORY_OK ){
		return check;
	}

	std::vector<s_armory_set_member> members;

	if( !armory_set_members( user_id, set, members, changes.left ) ){
		changes = {};
		return ARMORY_FAIL;
	}

	// Un statut qui interdit de changer d'arme refuse le set qui en changerait.
	if( !sd->sc.empty() && sd->sc.getSCE( SC_PYROCLASTIC ) != nullptr ){
		for( const s_armory_set_member& member : members ){
			const std::shared_ptr<item_data> id = item_db.find( member.row.item.nameid );
			const int16 inv_index = armory_find_in_bag( sd, member.row.item.unique_id );

			if( id != nullptr && id->type == IT_WEAPON && ( inv_index < 0 || sd->inventory.u.items_inventory[inv_index].equip == 0 ) ){
				changes = {};
				return ARMORY_EQUIP_LOCKED;
			}
		}
	}

	// 1. Ce qui sort de l'armurerie : les pièces rangées que CE personnage peut
	//    porter. Les autres restent rangées, une pièce non identifiée comprise.
	std::vector<const item_data*> taken;

	for( s_armory_set_member& member : members ){
		if( !armory_is_takeable( sd, member.row ) ){
			if( armory_find_in_bag( sd, member.row.item.unique_id ) < 0 ){
				member.skipped = true;
				changes.left++;
			}

			continue;
		}

		const std::shared_ptr<item_data> id = item_db.find( member.row.item.nameid );

		if( id == nullptr || member.row.item.identify == 0 || !pc_can_wear( sd, id.get() ) ){
			member.skipped = true;
			changes.left++;
			continue;
		}

		taken.push_back( id.get() );
	}

	check = armory_bag_room( sd, taken );

	if( check != ARMORY_OK ){
		changes = {};
		return check;
	}

	armory_log_context( ARMORY_LOG_SET_WEAR, set_no, set.name );

	// 2. Ce que le personnage porte avant le geste : ce qui n'y sera plus après
	//    est ce que le set a remplacé.
	std::vector<int16> worn_before;

	for( int16 i = 0; i < MAX_INVENTORY; i++ ){
		const struct item& it = sd->inventory.u.items_inventory[i];
		const struct item_data* id = sd->inventory_data[i];

		if( it.nameid != 0 && it.equip != 0 && id != nullptr && ( id->type == IT_WEAPON || id->type == IT_ARMOR ) ){
			worn_before.push_back( i );
		}
	}

	// 3. Les pièces rangées vont au sac. Aucune place du sac ne se déplace :
	//    un ajout prend une case libre, et enfiler ne change pas de case.
	std::vector<uint32> touched;

	for( s_armory_set_member& member : members ){
		if( member.skipped || !armory_is_takeable( sd, member.row ) ){
			continue;
		}

		const e_armory_result withdrawn = armory_withdraw_one( sd, member.row.piece_no, &member.row, true, nullptr, nullptr );

		if( withdrawn != ARMORY_OK ){
			ShowWarning( "armory_set_wear: piece %u of set %u of user %u stayed in the armory (%s).\n",
				member.row.piece_no, static_cast<uint32>( set_no ), user_id, armory_result_name( withdrawn ) );
			member.skipped = true;
			changes.left++;
			continue;
		}

		member.acted = true;
		member.taken = true;
		armory_touch( touched, member.row.piece_no );
	}

	// Les pièces sorties sont au sac : il se sauvegarde AVANT d'enfiler. Les
	// scripts d'équipement ne courent qu'ensuite, la table et le sac d'accord.
	// La sauvegarde de la fin du geste suivra : c'est son accusé qui lèvera
	// les transits, d'une fois pour tout le geste.
	if( !touched.empty() ){
		armory_save_inventory( sd, false );
	}

	// 4. Chaque pièce du set qui est dans le sac s'enfile, à sa place.
	std::unordered_set<uint64> set_unique_ids;

	for( s_armory_set_member& member : members ){
		if( member.skipped ){
			continue;
		}

		const int16 inv_index = armory_find_in_bag( sd, member.row.item.unique_id );
		// Une pièce que ce geste a sortie de l'armurerie est déjà comptée comme
		// déplacée : non enfilée, elle ne se compte pas en plus comme laissée.
		const bool withdrawn = member.taken;

		if( inv_index < 0 ){
			if( !withdrawn ){
				changes.left++;
			}

			continue;
		}

		set_unique_ids.insert( member.row.item.unique_id );

		const struct item& it = sd->inventory.u.items_inventory[inv_index];

		if( it.equip != 0 ){
			continue; // déjà portée
		}

		// Les refus de qui enfile à la main : pièce non identifiée, et ceux
		// que pc_equipitem() juge lui-même (job, niveau, statut).
		const int32 pos = it.identify != 0 && sd->inventory_data[inv_index] != nullptr ? pc_equippoint( sd, inv_index ) : 0;
		const int32 bit = static_cast<int32>( armory_slot_bit( member.slot ) );

		// Une pièce qui va à deux places (accessoire, arme d'une main d'un
		// personnage ambidextre) prend celle du set.
		if( pos == 0 || !pc_equipitem( sd, inv_index, ( pos & bit ) != 0 ? bit : pos ) ){
			if( !withdrawn ){
				changes.left++;
			}

			continue;
		}

		member.acted = true;
		armory_touch( touched, member.row.piece_no );
	}

	// 5. Ce que le set a fait retirer : à l'armurerie si le joueur l'a choisi
	//    et qu'elle l'accepte, sinon au sac, où c'est déjà.
	bool stored_replaced = false;

	// Ces pièces ne sont pas du set : leurs lignes gardent le geste pour cause,
	// sans le numéro ni le nom du set.
	armory_log_context( ARMORY_LOG_SET_WEAR );

	if( store_replaced ){
		std::vector<int16> replaced_places;

		for( const int16 inv_index : worn_before ){
			const struct item& it = sd->inventory.u.items_inventory[inv_index];

			// Un favori reste au sac, comme pour « ranger le non porté ».
			if( it.nameid != 0 && it.equip == 0 && it.favorite == 0 && ( it.unique_id == 0 || set_unique_ids.count( it.unique_id ) == 0 ) ){
				replaced_places.push_back( inv_index );
			}
		}

		// D'un lot : une lecture, un numéro et une écriture pour elles toutes.
		std::vector<s_armory_piece> replaced;
		// Le lot ne compte que les pièces qui pourraient entrer ; le verdict
		// compte tout ce qui reste au sac, relu plus bas.
		uint16 acceptable_left = 0;
		e_armory_result refusal = ARMORY_OK;

		const e_armory_result lot_result = armory_deposit_places( sd, replaced_places, static_cast<uint16>( replaced_places.size() ), replaced, acceptable_left, &refusal );

		// Ce qui en reste au sac, et pourquoi, part avec le verdict : le set est
		// porté quand même, une étagère pleine n'annule pas le geste. Une pièce
		// rangée a quitté sa place ; un exemplaire présent deux fois compte une
		// fois.
		std::unordered_set<uint64> left_ids;
		uint32 left = 0;

		for( const int16 inv_index : replaced_places ){
			const struct item& it = sd->inventory.u.items_inventory[inv_index];

			if( it.nameid == 0 || it.equip != 0 || ( it.unique_id != 0 && !left_ids.insert( it.unique_id ).second ) ){
				continue;
			}

			left++;
		}

		changes.replaced_kept = static_cast<uint16>( std::min<uint32>( left, UINT16_MAX ) );

		if( left == 0 ){
			changes.replaced_result = ARMORY_OK;
		}else if( lot_result == ARMORY_FAIL ){
			changes.replaced_result = ARMORY_FAIL;
		}else if( refusal != ARMORY_OK ){
			changes.replaced_result = refusal;
		}else if( lot_result != ARMORY_OK ){
			changes.replaced_result = lot_result;
		}else{
			// Une pièce restée sans raison dite : le verdict ne dit pas « rangé ».
			changes.replaced_result = ARMORY_FAIL;
		}

		for( const s_armory_piece& piece : replaced ){
			armory_touch( touched, piece.piece_no );
		}

		stored_replaced = !replaced.empty();
	}

	// Ce que le geste a fait : une pièce sortie de l'armurerie, ou une pièce
	// qu'il a enfilée et que le personnage porte encore. Une pièce du set
	// qu'une autre a fait retirer n'est pas comptée deux fois comme enfilée.
	for( const s_armory_set_member& member : members ){
		if( !member.acted ){
			continue;
		}

		const int16 inv_index = armory_find_in_bag( sd, member.row.item.unique_id );

		if( member.taken || ( inv_index >= 0 && sd->inventory.u.items_inventory[inv_index].equip != 0 ) ){
			changes.moved++;
		}
	}

	armory_log_context( ARMORY_LOG_SET_WEAR, set_no, set.name );

	if( changes.moved != 0 || stored_replaced || !touched.empty() ){
		armory_save_inventory( sd );
	}

	armory_log_set_header( sd, ARMORY_LOG_SET_WEAR, changes, store_replaced ? 1 : 0 );
	armory_collect_changes( sd, touched, changes );

	return ARMORY_OK;
}

e_armory_result armory_set_store( map_session_data* sd, uint16 set_no, s_armory_set_changes& changes ){
	nullpo_retr( ARMORY_FAIL, sd );

	changes = {};

	c_armory_log_scope scope;
	e_armory_result check = armory_gate( sd );

	if( check != ARMORY_OK ){
		return check;
	}

	// Avant de déshabiller : aucune pièce ne se range d'un sac non sauvegardé.
	if( armory_bag_unsaved_refusal( sd ) ){
		return ARMORY_UNAVAILABLE;
	}

	const uint32 user_id = sd->status.user_id;
	s_armory_set set;

	check = armory_set_read_one( user_id, set_no, set );

	if( check != ARMORY_OK ){
		return check;
	}

	std::vector<s_armory_set_member> members;

	if( !armory_set_members( user_id, set, members, changes.left ) ){
		changes = {};
		return ARMORY_FAIL;
	}

	// Ce que la session a du set : les pièces sorties qui sont dans son sac,
	// portées ou non. D'UN BLOC : si l'une est retenue sur le personnage, rien
	// n'est rangé.
	for( s_armory_set_member& member : members ){
		if( !armory_is_returnable( sd, member.row ) ){
			member.skipped = true; // déjà rangée, ou en transit chez un autre

			if( !armory_is_takeable( sd, member.row ) ){
				changes.left++;
			}

			continue;
		}

		const int16 inv_index = armory_find_in_bag( sd, member.row.item.unique_id );

		if( inv_index < 0 ){
			member.skipped = true;
			changes.left++;
			continue;
		}

		if( sd->inventory.u.items_inventory[inv_index].equip != 0 && armory_unequip_locked( sd, inv_index ) ){
			changes = {};
			return ARMORY_EQUIP_LOCKED;
		}
	}

	// Les pièces portées quittent d'abord le personnage, TOUTES : leurs scripts
	// de retrait courent avant la première écriture, aucun entre deux.
	bool unequipped = false;

	for( s_armory_set_member& member : members ){
		if( member.skipped ){
			continue;
		}

		const int16 inv_index = armory_find_in_bag( sd, member.row.item.unique_id );

		if( inv_index < 0 ){
			member.skipped = true;
			changes.left++;
		}else if( sd->inventory.u.items_inventory[inv_index].equip != 0 ){
			if( armory_unequip( sd, inv_index ) ){
				unequipped = true;
			}else{
				member.skipped = true;
				changes.left++;
			}
		}
	}

	// Un script de retrait a pu changer ce que le geste permet.
	if( unequipped ){
		check = armory_gate( sd );

		if( check != ARMORY_OK ){
			changes = {};
			return check;
		}
	}

	armory_log_context( ARMORY_LOG_SET_STORE, set_no, set.name );

	std::vector<uint32> touched;

	for( const s_armory_set_member& member : members ){
		if( member.skipped ){
			continue;
		}

		// La ligne sortie vient d'être lue : la pièce y revient sans autre
		// lecture. Une pièce qu'un script de retrait a remise sur le personnage
		// reste au sac : la déshabiller ferait courir son script après des
		// écritures.
		const int16 inv_index = armory_find_in_bag( sd, member.row.item.unique_id );
		e_armory_result deposited = ARMORY_NOT_IN_BAG;

		if( inv_index >= 0 ){
			deposited = sd->inventory.u.items_inventory[inv_index].equip != 0 ? ARMORY_EQUIP_LOCKED : armory_deposit_one( sd, inv_index, nullptr, &member.row );
		}

		if( deposited != ARMORY_OK ){
			// Une pièce devenue inacceptable depuis sa sortie (liée en la
			// portant) reste au sac.
			changes.left++;
			continue;
		}

		changes.moved++;
		armory_touch( touched, member.row.piece_no );
	}

	if( changes.moved != 0 ){
		armory_save_inventory( sd );
	}

	armory_log_set_header( sd, ARMORY_LOG_SET_STORE, changes );
	armory_collect_changes( sd, touched, changes );

	return ARMORY_OK;
}

e_armory_result armory_set_copy( map_session_data* sd, uint16 source_no, const char* raw_name, size_t raw_name_len, s_armory_set& set, uint16& placed ){
	nullpo_retr( ARMORY_FAIL, sd );

	set = {};
	placed = 0;

	c_armory_log_scope scope;
	e_armory_result check = armory_gate( sd );

	if( check != ARMORY_OK ){
		return check;
	}

	char name[ARMORY_SET_NAME_LENGTH + 1];

	if( !armory_set_clean_name( raw_name, raw_name_len, name ) ){
		return ARMORY_BAD_NAME;
	}

	const uint32 user_id = sd->status.user_id;
	s_armory_set source;

	check = armory_set_read_one( user_id, source_no, source );

	if( check != ARMORY_OK ){
		return check;
	}

	const uint32 max_sets = static_cast<uint32>( battle_config.armory_max_sets );
	uint32 count = 0;

	if( !armory_set_count( user_id, count ) ){
		return ARMORY_FAIL;
	}

	if( count >= max_sets ){
		return ARMORY_SETS_FULL;
	}

	const uint32 set_no = armory_next_set_no( user_id );

	if( set_no == 0 || set_no > UINT16_MAX ){
		return ARMORY_FAIL;
	}

	// Les places sont celles que la source vient de donner : la session tient
	// le verrou, aucun autre compte de jeu ne les change entre-temps.
	std::vector<std::pair<uint8, uint32>> places;

	for( uint8 slot = 0; slot < ARMORY_SET_SLOTS; slot++ ){
		if( source.pieces[slot] != 0 ){
			places.emplace_back( slot, source.pieces[slot] );
		}
	}

	// La copie et ses places d'une transaction, sous le plafond.
	check = armory_set_write( user_id, set_no, name, source.kind, source.job, source.color, max_sets, places );

	if( check != ARMORY_OK ){
		return check;
	}

	placed = static_cast<uint16>( places.size() );
	set = source;
	set.set_no = static_cast<uint16>( set_no );
	set.order = static_cast<uint16>( set_no );
	set.locked = false;
	safestrncpy( set.name, name, sizeof( set.name ) );

	s_armory_log_line line( ARMORY_LOG_SET_COPY );

	line.set_no = set.set_no;
	line.set_name = name;
	line.detail = static_cast<int32>( source_no );
	line.amount = placed;
	armory_log_push( sd, line );

	return ARMORY_OK;
}

e_armory_result armory_favorite( map_session_data* sd, uint32 piece_no, bool favorite, s_armory_piece& piece, bool& changed, int16& bag_index ){
	nullpo_retr( ARMORY_FAIL, sd );

	piece = {};
	changed = false;
	bag_index = -1;

	c_armory_log_scope scope;

	// Une étoile ne déplace rien : le verrou suffit, sans armory_gate().
	if( armory_disabled ){
		return ARMORY_UNAVAILABLE;
	}

	if( sd->status.user_id == 0 ){
		return ARMORY_NO_ACCOUNT;
	}

	if( !armory_is_open( sd ) ){
		return ARMORY_NOT_OPEN;
	}

	if( piece_no == 0 ){
		return ARMORY_NO_PIECE;
	}

	const uint32 user_id = sd->status.user_id;
	s_armory_piece row;
	bool cited = false;

	switch( armory_select_one( user_id, "piece_no", piece_no, row, &cited ) ){
		case ARMORY_READ_FOUND:
			break;
		case ARMORY_READ_NONE:
			return ARMORY_NO_PIECE;
		default:
			return ARMORY_FAIL;
	}

	// Reprise hors de tout set : le retrait l'a déjà dite partie.
	if( ( row.state == ARMORY_PIECE_LEAVING || row.state == ARMORY_PIECE_HELD_LEAVING ) && !cited ){
		return ARMORY_NO_PIECE;
	}

	const char wanted = favorite ? 1 : 0;
	const struct item* changed_item = nullptr;

	if( armory_is_takeable( sd, row ) ){
		if( ( row.item.favorite != 0 ) != favorite ){
			// La requête revérifie l'exemplaire et l'état qu'elle vient de lire.
			if( Sql_Query( mmysql_handle,
					"UPDATE `armory_piece` SET `favorite`='%u' WHERE `user_id`='%u' AND `piece_no`='%u' AND `unique_id`='%" PRIu64 "' AND `state`='%u'",
					static_cast<uint32>( wanted ), user_id, piece_no, row.item.unique_id, static_cast<uint32>( row.state ) ) != SQL_SUCCESS ){
				Sql_ShowDebug( mmysql_handle );
				return ARMORY_FAIL;
			}

			if( Sql_NumRowsAffected( mmysql_handle ) == 0 ){
				armory_log_piece( sd, ARMORY_LOG_CHANGED_UNDER, piece_no, row.item, ARMORY_LOG_FAVORITE );
				return ARMORY_FAIL;
			}

			row.item.favorite = wanted;
			changed = true;
			changed_item = &row.item;
		}
	}else{
		const int16 inv_index = armory_is_returnable( sd, row ) ? armory_find_in_bag( sd, row.item.unique_id ) : -1;

		if( inv_index < 0 ){
			return ARMORY_PIECE_AWAY;
		}

		struct item& carried = sd->inventory.u.items_inventory[inv_index];

		if( ( carried.favorite != 0 ) != favorite ){
			carried.favorite = wanted;
			changed = true;
			changed_item = &carried;
			bag_index = inv_index;
		}
	}

	if( changed ){
		s_armory_log_line line( ARMORY_LOG_FAVORITE );

		line.piece_no = piece_no;
		line.item = changed_item;
		line.amount = favorite ? 1 : 0;
		line.detail = bag_index >= 0 ? 1 : 0;
		armory_log_push( sd, line );
	}

	armory_view( sd, row );
	piece = row;

	return ARMORY_OK;
}

/* ------------------------------------------------------------------------- *
 * L'inspection par le staff
 * ------------------------------------------------------------------------- */

/// Le nombre de pièces qu'une requête de restitution nomme.
static const size_t ARMORY_RESTORE_ROWS_PER_QUERY = 200;

/// Les colonnes de `storage` qu'une restitution écrit, et ce que la ligne de
/// `armory_piece` leur donne : une pièce, non portée, sans durée, non classée
/// (partition 0), avec son étoile.
static const char ARMORY_RESTORE_STORAGE_COLUMNS[] =
	"`account_id`,`nameid`,`amount`,`equip`,`identify`,`refine`,`attribute`,"
	"`card0`,`card1`,`card2`,`card3`,"
	"`option_id0`,`option_val0`,`option_parm0`,`option_id1`,`option_val1`,`option_parm1`,"
	"`option_id2`,`option_val2`,`option_parm2`,`option_id3`,`option_val3`,`option_parm3`,"
	"`option_id4`,`option_val4`,`option_parm4`,"
	"`expire_time`,`bound`,`unique_id`,`enchantgrade`,`partition_id`,`favorite`";
static const char ARMORY_RESTORE_PIECE_COLUMNS[] =
	"`nameid`,'1','0',`identify`,`refine`,`attribute`,"
	"`card0`,`card1`,`card2`,`card3`,"
	"`option_id0`,`option_val0`,`option_parm0`,`option_id1`,`option_val1`,`option_parm1`,"
	"`option_id2`,`option_val2`,`option_parm2`,`option_id3`,`option_val3`,`option_parm3`,"
	"`option_id4`,`option_val4`,`option_parm4`,"
	"'0',`bound`,`unique_id`,`enchantgrade`,'0',`favorite`";

/* ------------------------------------------------------------------------- *
 * Le verrou, la marque et le rang d'un set
 * ------------------------------------------------------------------------- */

e_armory_result armory_set_style( map_session_data* sd, uint16 set_no, uint8 color, bool locked, s_armory_set& set, bool& changed ){
	nullpo_retr( ARMORY_FAIL, sd );

	set = {};
	changed = false;

	c_armory_log_scope scope;
	e_armory_result check = armory_gate( sd );

	if( check != ARMORY_OK ){
		return check;
	}

	const uint32 user_id = sd->status.user_id;

	check = armory_set_read_one( user_id, set_no, set );

	if( check != ARMORY_OK ){
		return check;
	}

	if( set.color == color && set.locked == locked ){
		return ARMORY_OK;
	}

	if( Sql_Query( mmysql_handle, "UPDATE `armory_set` SET `color`='%u',`locked`='%u' WHERE `user_id`='%u' AND `set_no`='%u'",
			static_cast<uint32>( color ), locked ? 1u : 0u, user_id, static_cast<uint32>( set_no ) ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );

		// La requête a pu passer sans que sa réponse revienne : le set se relit.
		s_armory_set now;

		if( armory_set_read_one( user_id, set_no, now ) != ARMORY_OK || now.color != color || now.locked != locked ){
			return ARMORY_FAIL;
		}
	}else if( Sql_NumRowsAffected( mmysql_handle ) == 0 ){
		// Lu à l'instant sous le verrou, il a disparu entre-temps.
		return ARMORY_NO_SET;
	}

	s_armory_log_line line( ARMORY_LOG_SET_STYLE );

	line.set_no = set_no;
	line.set_name = set.name;
	line.detail = static_cast<int32>( color );
	line.amount = locked ? 1 : 0;
	line.amount_left = static_cast<uint32>( set.color ) + ( set.locked ? 256 : 0 );
	armory_log_push( sd, line );

	set.color = color;
	set.locked = locked;
	changed = true;

	return ARMORY_OK;
}

/// Le rang de chaque set dans `order` : son indice plus un.
static StringBuf* armory_order_query( StringBuf& buf, uint32 user_id, const std::vector<s_armory_set>& moved ){
	StringBuf_Init( &buf );
	StringBuf_AppendStr( &buf, "UPDATE `armory_set` SET `sort_order` = CASE `set_no`" );

	for( const s_armory_set& set : moved ){
		StringBuf_Printf( &buf, " WHEN '%u' THEN '%u'", static_cast<uint32>( set.set_no ), static_cast<uint32>( set.order ) );
	}

	StringBuf_Printf( &buf, " ELSE `sort_order` END WHERE `user_id`='%u' AND `set_no` IN (", user_id );

	for( size_t i = 0; i < moved.size(); i++ ){
		StringBuf_Printf( &buf, "%s'%u'", i == 0 ? "" : ",", static_cast<uint32>( moved[i].set_no ) );
	}

	StringBuf_AppendStr( &buf, ")" );

	return &buf;
}

e_armory_result armory_set_move( map_session_data* sd, uint16 set_no, uint16 before_no, std::vector<s_armory_set>& moved ){
	nullpo_retr( ARMORY_FAIL, sd );

	moved.clear();

	c_armory_log_scope scope;
	const e_armory_result check = armory_gate( sd );

	if( check != ARMORY_OK ){
		return check;
	}

	if( set_no == 0 ){
		return ARMORY_NO_SET;
	}

	const uint32 user_id = sd->status.user_id;
	std::vector<s_armory_set> sets;

	switch( armory_set_read( user_id, 0, sets ) ){
		case ARMORY_READ_FOUND:
			break;
		case ARMORY_READ_NONE:
			return ARMORY_NO_SET;
		default:
			return ARMORY_FAIL;
	}

	auto rank_of = [&sets]( uint16 wanted ){
		for( size_t i = 0; i < sets.size(); i++ ){
			if( sets[i].set_no == wanted ){
				return static_cast<int32>( i );
			}
		}

		return -1;
	};

	const int32 from = rank_of( set_no );

	if( from < 0 || ( before_no != 0 && rank_of( before_no ) < 0 ) ){
		return ARMORY_NO_SET;
	}

	if( before_no == set_no ){
		return ARMORY_OK;
	}

	// La grille telle qu'elle sera : le set ôté, puis remis devant l'autre.
	std::vector<s_armory_set> order = sets;
	const s_armory_set dragged = order[from];

	order.erase( order.begin() + from );

	auto at = order.end();

	for( auto it = order.begin(); it != order.end(); ++it ){
		if( it->set_no == before_no ){
			at = it;
			break;
		}
	}

	order.insert( at, dragged );

	for( size_t i = 0; i < order.size(); i++ ){
		const uint16 rank = static_cast<uint16>( i + 1 );

		if( order[i].order != rank ){
			order[i].order = rank;
			moved.push_back( order[i] );
		}
	}

	if( moved.empty() ){
		return ARMORY_OK;
	}

	StringBuf buf;

	if( Sql_QueryStr( mmysql_handle, StringBuf_Value( armory_order_query( buf, user_id, moved ) ) ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );

		// UNE requête : tout l'ordre a changé, ou rien. Sa réponse a pu se
		// perdre : la base dit lequel.
		std::vector<s_armory_set> now;

		if( armory_set_read( user_id, 0, now ) != ARMORY_READ_FOUND ){
			moved.clear();
			return ARMORY_FAIL;
		}

		for( const s_armory_set& wanted : moved ){
			bool found = false;

			for( const s_armory_set& seen : now ){
				if( seen.set_no == wanted.set_no ){
					found = seen.order == wanted.order;
					break;
				}
			}

			if( !found ){
				moved.clear();
				return ARMORY_FAIL;
			}
		}

		ShowWarning( "armory_set_move: the order of the sets of user %u reported an error but took place.\n", user_id );
	}

	s_armory_log_line line( ARMORY_LOG_SET_MOVE );

	line.set_no = set_no;
	line.set_name = dragged.name;
	line.detail = static_cast<int32>( before_no );
	line.amount = static_cast<uint32>( moved.size() );
	armory_log_push( sd, line );

	return ARMORY_OK;
}

/* ------------------------------------------------------------------------- *
 * Les gestes groupés
 * ------------------------------------------------------------------------- */

/// La place tient-elle encore l'objet que le geste y a lu ? Un exemplaire
/// sans identifiant n'en reçoit un qu'à son dépôt.
static bool armory_place_holds( const struct item& now, const struct item& seen ){
	return now.nameid == seen.nameid && ( seen.unique_id == 0 || now.unique_id == seen.unique_id );
}

bool armory_refusal_is_per_piece( e_armory_result result ){
	switch( result ){
		case ARMORY_NO_PIECE:
		case ARMORY_PIECE_AWAY:
		case ARMORY_ALREADY_STORED:
		case ARMORY_NOT_IN_BAG:
		case ARMORY_NOT_EQUIPMENT:
		case ARMORY_RENTAL:
		case ARMORY_BOUND:
		case ARMORY_EQUIP_SWITCH:
		case ARMORY_NOT_STORABLE:
		case ARMORY_NO_UNIQUE_ID:
		case ARMORY_DUPLICATE:
		case ARMORY_ITEM_GONE:
		case ARMORY_EQUIP_LOCKED:
		case ARMORY_FULL:
		case ARMORY_COSTUMES_FULL:
			return true;
		default:
			return false;
	}
}

/// Note le refus d'une entrée. Vrai si le lot continue.
static bool armory_many_refused( s_armory_many_result& out, e_armory_result& first, size_t rank, e_armory_result result ){
	if( first == ARMORY_OK ){
		first = result;
		out.first_refused = static_cast<uint16>( rank + 1 );
	}

	if( armory_refusal_is_per_piece( result ) ){
		return true;
	}

	out.stopped_at = static_cast<uint16>( rank + 1 );
	out.stop = result;

	return false;
}

/// Un refus qui arrête le lot avant sa première entrée. Rend ce refus.
static e_armory_result armory_many_halted( s_armory_many_result& out, e_armory_result result ){
	out.first_refused = 1;
	out.stopped_at = 1;
	out.stop = result;

	return result;
}

/// L'en-tête d'un geste groupé, en tête de ses lignes.
static void armory_many_header( map_session_data* sd, e_armory_log_action action, const s_armory_many_result& out, size_t asked ){
	if( out.done == 0 ){
		return;
	}

	s_armory_log_line line( action );

	line.amount = out.done;
	line.amount_left = static_cast<uint32>( asked - out.done );
	line.first = true;
	armory_log_push( sd, line );
}

e_armory_result armory_withdraw_many( map_session_data* sd, const std::vector<uint32>& piece_nos, s_armory_many_result& out ){
	nullpo_retr( ARMORY_FAIL, sd );

	out = {};

	c_armory_log_scope scope;
	e_armory_result first = armory_gate( sd );

	if( first != ARMORY_OK ){
		return armory_many_halted( out, first );
	}

	armory_log_context( ARMORY_LOG_WITHDRAW_MANY );

	for( size_t i = 0; i < piece_nos.size(); i++ ){
		s_armory_piece piece = {};
		bool kept = false;
		const e_armory_result result = armory_withdraw_one( sd, piece_nos[i], nullptr, false, &piece, &kept );

		if( result == ARMORY_OK ){
			out.done++;

			if( kept ){
				out.changed.push_back( piece );
			}else{
				out.gone.push_back( piece.piece_no );
			}

			continue;
		}

		if( !armory_many_refused( out, first, i, result ) ){
			break;
		}
	}

	armory_many_header( sd, ARMORY_LOG_WITHDRAW_MANY, out, piece_nos.size() );

	if( out.done != 0 ){
		armory_save_inventory( sd );
	}

	return first;
}

e_armory_result armory_deposit_many( map_session_data* sd, const std::vector<int16>& inv_indexes, s_armory_many_result& out ){
	nullpo_retr( ARMORY_FAIL, sd );

	out = {};

	c_armory_log_scope scope;
	e_armory_result first = armory_gate( sd );

	if( first != ARMORY_OK ){
		return armory_many_halted( out, first );
	}

	// Avant de déshabiller : aucune pièce ne se range d'un sac non sauvegardé.
	if( armory_bag_unsaved_refusal( sd ) ){
		return armory_many_halted( out, ARMORY_UNAVAILABLE );
	}

	// Toute ligne du lot le nomme, doublons des pièces portées compris.
	armory_log_context( ARMORY_LOG_DEPOSIT_MANY );

	const size_t count = inv_indexes.size();
	// Le refus de chaque entrée, ARMORY_OK tant qu'elle reste à ranger, et
	// l'objet que sa place tenait quand le lot l'a lue.
	std::vector<e_armory_result> fate( count, ARMORY_OK );
	std::vector<struct item> seen( count );
	std::vector<uint64> unique_ids;
	bool any_worn = false;

	// 1. Une place vide ou hors du sac ne refuse qu'elle-même : la pièce a pu
	//    partir par un geste précédent.
	for( size_t i = 0; i < count; i++ ){
		const int16 inv_index = inv_indexes[i];

		if( inv_index < 0 || inv_index >= MAX_INVENTORY || sd->inventory.u.items_inventory[inv_index].nameid == 0 ){
			fate[i] = ARMORY_ITEM_GONE;
			continue;
		}

		seen[i] = sd->inventory.u.items_inventory[inv_index];
		any_worn = any_worn || seen[i].equip != 0;

		if( seen[i].unique_id != 0 ){
			unique_ids.push_back( seen[i].unique_id );
		}
	}

	// 2. Les pièces portées quittent le personnage AVANT la première écriture,
	//    toutes : leurs scripts de retrait courent avant, aucun entre une
	//    écriture et la sauvegarde du sac qui la porte. Chacune se juge d'abord
	//    comme le dépôt unitaire la jugerait à son rang — un refus ne déshabille
	//    personne —, plafond compris : les pièces neuves qui la précèdent dans la
	//    liste y entrent avant elle.
	size_t stop = count; // le rang du premier refus qui arrêterait le lot

	if( any_worn ){
		s_armory_counts counts;
		std::unordered_map<uint64, s_armory_piece> rows;

		if( !armory_lookup( sd->status.user_id, unique_ids, counts, rows ) ){
			return armory_many_halted( out, ARMORY_FAIL );
		}

		uint32 pending[ARMORY_FAMILY_COUNT] = {};

		for( size_t i = 0; i < count && stop == count; i++ ){
			if( fate[i] != ARMORY_OK ){
				continue;
			}

			const int16 inv_index = inv_indexes[i];
			const struct item& it = seen[i];
			const auto found = it.unique_id != 0 ? rows.find( it.unique_id ) : rows.end();
			const bool fresh = found == rows.end();
			const e_armory_family family = armory_family_of( it.nameid );
			e_armory_result judged = armory_check_item( sd, inv_index );

			if( judged == ARMORY_OK && it.equip != 0 && armory_unequip_locked( sd, inv_index ) ){
				judged = ARMORY_EQUIP_LOCKED;
			}

			if( judged == ARMORY_OK && !fresh && !armory_is_returnable( sd, found->second ) ){
				judged = ARMORY_DUPLICATE;
			}

			if( judged == ARMORY_OK && fresh && !counts.fits( family, pending[family] + 1 ) ){
				judged = armory_family_full( family );
			}

			if( judged == ARMORY_OK && fresh ){
				pending[family]++;
			}

			// Une pièce au sac se juge à son rang, par le dépôt lui-même.
			if( it.equip == 0 || judged == ARMORY_OK ){
				continue;
			}

			if( judged == ARMORY_DUPLICATE && !armory_note_held_twin( sd, found->second, it ) ){
				armory_note_duplicate_deposit( sd, it, found->second.piece_no );
			}

			fate[i] = judged;

			if( !armory_refusal_is_per_piece( judged ) ){
				stop = i;
			}
		}

		bool unequipped = false;

		for( size_t i = 0; i < stop; i++ ){
			if( fate[i] != ARMORY_OK || seen[i].equip == 0 ){
				continue;
			}

			const struct item& now = sd->inventory.u.items_inventory[inv_indexes[i]];

			// Partie par le script de retrait d'une autre pièce.
			if( !armory_place_holds( now, seen[i] ) ){
				fate[i] = ARMORY_ITEM_GONE;
				continue;
			}

			// Déjà dévêtue : citée deux fois, ou retirée par un autre script.
			if( now.equip == 0 ){
				continue;
			}

			if( armory_unequip( sd, inv_indexes[i] ) ){
				unequipped = true;
			}else{
				// Son propre script de retrait a pu la détruire.
				fate[i] = armory_place_holds( sd->inventory.u.items_inventory[inv_indexes[i]], seen[i] ) ? ARMORY_EQUIP_LOCKED : ARMORY_ITEM_GONE;
			}
		}

		// Un script de retrait a pu changer ce que le geste permet.
		if( unequipped ){
			first = armory_gate( sd );

			if( first != ARMORY_OK ){
				return armory_many_halted( out, first );
			}
		}
	}

	// 3. Les dépôts, dans l'ordre de la liste. Une place qui ne tient plus
	//    l'objet lu (un script de retrait l'a ôté) ne refuse qu'elle-même, comme
	//    une pièce qu'un script a mise sur le personnage : la déshabiller ferait
	//    courir son script après des écritures (EQUIP_LOCKED). Un refus qui
	//    arrête le lot laisse au sac, dévêtues, les pièces suivantes.
	for( size_t i = 0; i < count; i++ ){
		if( fate[i] == ARMORY_OK ){
			const struct item& now = sd->inventory.u.items_inventory[inv_indexes[i]];

			if( !armory_place_holds( now, seen[i] ) ){
				fate[i] = ARMORY_ITEM_GONE;
			}else if( now.equip != 0 ){
				fate[i] = ARMORY_EQUIP_LOCKED;
			}
		}

		if( fate[i] == ARMORY_OK ){
			s_armory_piece piece = {};

			fate[i] = armory_deposit_one( sd, inv_indexes[i], &piece, nullptr );

			if( fate[i] == ARMORY_OK ){
				out.done++;
				out.changed.push_back( piece );
				continue;
			}
		}

		if( !armory_many_refused( out, first, i, fate[i] ) ){
			break;
		}
	}

	armory_many_header( sd, ARMORY_LOG_DEPOSIT_MANY, out, count );

	if( out.done != 0 ){
		armory_save_inventory( sd );
	}

	return first;
}

/* ------------------------------------------------------------------------- *
 * Le journal lu par le joueur
 * ------------------------------------------------------------------------- */

/// Les lignes que le joueur lit : ses gestes, les transits résolus, et les
/// mouvements que le staff a faits dans son armurerie.
static const e_armory_log_action ARMORY_LOG_PLAYER_ACTIONS[] = {
	ARMORY_LOG_DEPOSIT, ARMORY_LOG_WITHDRAW, ARMORY_LOG_RETURN_WAS, ARMORY_LOG_ROW_DROPPED, ARMORY_LOG_REGISTERED,
	ARMORY_LOG_DEPOSIT_UNWORN, ARMORY_LOG_LOOK, ARMORY_LOG_FAVORITE,
	ARMORY_LOG_SET_CREATE, ARMORY_LOG_SET_RENAME, ARMORY_LOG_SET_DELETE, ARMORY_LOG_SET_PLACE, ARMORY_LOG_SET_CLEAR,
	ARMORY_LOG_SET_TAKE, ARMORY_LOG_SET_WEAR, ARMORY_LOG_SET_STORE, ARMORY_LOG_SET_COPY,
	ARMORY_LOG_DEPOSIT_MANY, ARMORY_LOG_WITHDRAW_MANY, ARMORY_LOG_SET_STYLE, ARMORY_LOG_SET_MOVE,
	ARMORY_LOG_TRANSIT_TO_BAG, ARMORY_LOG_TRANSIT_TO_ARMORY, ARMORY_LOG_TRANSIT_EARLY,
	ARMORY_LOG_STAFF_RESTORE, ARMORY_LOG_STAFF_RESTORED, ARMORY_LOG_STAFF_SETTLE,
};

/// Les gestes du staff que le joueur lit sans le nom de leur auteur, ni
/// celui des lignes qu'ils causent.
static const e_armory_log_action ARMORY_LOG_STAFF_MOVES[] = {
	ARMORY_LOG_STAFF_RESTORE, ARMORY_LOG_STAFF_RESTORED, ARMORY_LOG_STAFF_SETTLE,
};

static std::string armory_log_action_list( const e_armory_log_action* actions, size_t count ){
	std::string list;

	for( size_t i = 0; i < count; i++ ){
		if( i != 0 ){
			list += ',';
		}

		list += std::to_string( static_cast<uint32>( actions[i] ) );
	}

	return list;
}

e_armory_result armory_log_read( map_session_data* sd, uint64 before, uint16 limit, std::vector<s_armory_log_entry>& entries, bool& more ){
	nullpo_retr( ARMORY_FAIL, sd );

	entries.clear();
	more = false;

	if( armory_disabled ){
		return ARMORY_UNAVAILABLE;
	}

	if( sd->status.user_id == 0 ){
		return ARMORY_NO_ACCOUNT;
	}

	if( !armory_is_open( sd ) ){
		return ARMORY_NOT_OPEN;
	}

	if( limit == 0 ){
		return ARMORY_OK;
	}

	static const std::string player_actions = armory_log_action_list( ARMORY_LOG_PLAYER_ACTIONS, ARRAYLENGTH( ARMORY_LOG_PLAYER_ACTIONS ) );
	static const std::string staff_moves = armory_log_action_list( ARMORY_LOG_STAFF_MOVES, ARRAYLENGTH( ARMORY_LOG_STAFF_MOVES ) );

	StringBuf buf;

	StringBuf_Init( &buf );
	StringBuf_AppendStr( &buf, "SELECT `id`,UNIX_TIMESTAMP(`time`),`action`,`cause`,`piece_no`,`set_no`,`slot`,`detail`,`amount`,`amount_left`,"
		"`nameid`,`refine`,`enchantgrade`,`card0`,`card1`,`card2`,`card3`,"
		"`option_id0`,`option_val0`,`option_parm0`,`option_id1`,`option_val1`,`option_parm1`,"
		"`option_id2`,`option_val2`,`option_parm2`,`option_id3`,`option_val3`,`option_parm3`,"
		"`option_id4`,`option_val4`,`option_parm4`," );
	// Un geste du staff, ou une ligne qu'il a causée, ne dit pas qui l'a fait.
	StringBuf_Printf( &buf, "IF(`action` IN (%s) OR `cause` IN (%s),'',`char_name`),`set_name`,`set_name_was` FROM `armory_log` WHERE `user_id`='%u'",
		staff_moves.c_str(), staff_moves.c_str(), sd->status.user_id );

	if( before != 0 ){
		StringBuf_Printf( &buf, " AND `id`<'%" PRIu64 "'", before );
	}

	// Une ligne de plus que demandé dit s'il en reste.
	StringBuf_Printf( &buf, " AND `action` IN (%s) ORDER BY `id` DESC LIMIT %u", player_actions.c_str(), static_cast<uint32>( limit ) + 1 );

	if( Sql_QueryStr( mmysql_handle, StringBuf_Value( &buf ) ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return ARMORY_FAIL;
	}

	static const size_t COLUMNS = 35;
	static const size_t FIRST_CARD = 13;
	static const size_t FIRST_OPTION = FIRST_CARD + MAX_SLOTS;
	static const size_t CHAR_NAME = FIRST_OPTION + MAX_ITEM_RDM_OPT * 3;
	static_assert( CHAR_NAME + 3 == COLUMNS, "les colonnes lues par armory_log_read" );

	bool complete = true;
	int32 fetched;

	while( ( fetched = Sql_NextRow( mmysql_handle ) ) == SQL_SUCCESS ){
		char* data[COLUMNS] = {};
		size_t lengths[COLUMNS] = {};

		for( size_t column = 0; column < COLUMNS; column++ ){
			if( Sql_GetData( mmysql_handle, column, &data[column], &lengths[column] ) != SQL_SUCCESS || data[column] == nullptr ){
				complete = false;
			}
		}

		if( !complete ){
			break;
		}

		if( entries.size() == limit ){
			more = true;
			break;
		}

		s_armory_log_entry entry = {};

		entry.cursor = strtoull( data[0], nullptr, 10 );
		entry.time = static_cast<uint32>( strtoul( data[1], nullptr, 10 ) );
		entry.action = static_cast<uint8>( strtoul( data[2], nullptr, 10 ) );
		entry.cause = static_cast<uint8>( strtoul( data[3], nullptr, 10 ) );
		entry.piece_no = static_cast<uint32>( strtoul( data[4], nullptr, 10 ) );
		entry.set_no = static_cast<uint16>( strtoul( data[5], nullptr, 10 ) );
		entry.slot = static_cast<uint8>( strtoul( data[6], nullptr, 10 ) );
		entry.detail = static_cast<int32>( strtol( data[7], nullptr, 10 ) );
		entry.amount = static_cast<uint32>( strtoul( data[8], nullptr, 10 ) );
		entry.amount_left = static_cast<uint32>( strtoul( data[9], nullptr, 10 ) );
		entry.item.nameid = static_cast<t_itemid>( strtoul( data[10], nullptr, 10 ) );
		entry.item.refine = static_cast<char>( strtoul( data[11], nullptr, 10 ) );
		entry.item.enchantgrade = static_cast<uint8>( strtoul( data[12], nullptr, 10 ) );

		for( size_t i = 0; i < MAX_SLOTS; i++ ){
			entry.item.card[i] = static_cast<t_itemid>( strtoul( data[FIRST_CARD + i], nullptr, 10 ) );
		}

		for( size_t i = 0; i < MAX_ITEM_RDM_OPT; i++ ){
			entry.item.option[i].id = static_cast<int16>( strtol( data[FIRST_OPTION + i * 3], nullptr, 10 ) );
			entry.item.option[i].value = static_cast<int16>( strtol( data[FIRST_OPTION + i * 3 + 1], nullptr, 10 ) );
			entry.item.option[i].param = static_cast<char>( strtol( data[FIRST_OPTION + i * 3 + 2], nullptr, 10 ) );
		}

		safestrncpy( entry.char_name, data[CHAR_NAME], sizeof( entry.char_name ) );
		memcpy( entry.set_name, data[CHAR_NAME + 1], std::min( lengths[CHAR_NAME + 1], static_cast<size_t>( ARMORY_SET_NAME_LENGTH ) ) );
		memcpy( entry.set_name_was, data[CHAR_NAME + 2], std::min( lengths[CHAR_NAME + 2], static_cast<size_t>( ARMORY_SET_NAME_LENGTH ) ) );
		entries.push_back( entry );
	}

	if( fetched == SQL_ERROR ){
		Sql_ShowDebug( mmysql_handle );
		complete = false;
	}

	Sql_FreeResult( mmysql_handle );

	// Une page partielle passerait pour la fin du journal.
	if( !complete ){
		entries.clear();
		more = false;
		return ARMORY_FAIL;
	}

	return ARMORY_OK;
}

/// Lit le premier champ, entier, de la première ligne d'une requête.
static bool armory_query_uint( const char* query, uint32& value ){
	value = 0;

	if( Sql_QueryStr( mmysql_handle, query ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return false;
	}

	bool read = false;
	char* data = nullptr;

	if( Sql_NextRow( mmysql_handle ) == SQL_SUCCESS && Sql_GetData( mmysql_handle, 0, &data, nullptr ) == SQL_SUCCESS && data != nullptr ){
		value = static_cast<uint32>( strtoul( data, nullptr, 10 ) );
		read = true;
	}

	Sql_FreeResult( mmysql_handle );

	return read;
}

/// Une requête qui écrit ; rend le nombre de lignes touchées, -1 sur un échec.
static int64 armory_exec( const std::string& query ){
	if( Sql_QueryStr( mmysql_handle, query.c_str() ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return -1;
	}

	return static_cast<int64>( Sql_NumRowsAffected( mmysql_handle ) );
}

/// Le compte de jeu qui tient l'armurerie de ce compte Moonlight, 0 si personne.
static uint32 armory_holder_of( uint32 user_id ){
	const auto it = armory_holders.find( user_id );

	if( it == armory_holders.end() ){
		return 0;
	}

	const map_session_data* holder = map_id2sd( it->second );

	return holder != nullptr && armory_is_open( holder ) && holder->status.user_id == user_id ? it->second : 0;
}

/// La ligne d'en-tête d'un geste du staff, sous le compte Moonlight visé.
static void armory_log_staff( map_session_data* staff, e_armory_log_action action, const s_armory_staff_target& target, uint32 amount = 0, uint32 amount_left = 0 ){
	s_armory_log_line line( action );

	line.user_id = target.user_id;
	line.target_account_id = target.account_id;
	line.target_char_id = target.char_id;
	line.amount = amount;
	line.amount_left = amount_left;
	line.first = true;
	armory_log_push( staff, line );
}

e_armory_result armory_staff_find( const char* char_name, s_armory_staff_target& target ){
	target = {};

	if( char_name == nullptr || *char_name == '\0' ){
		return ARMORY_NO_PIECE;
	}

	char escaped_name[NAME_LENGTH * 2 + 1];

	Sql_EscapeStringLen( mmysql_handle, escaped_name, char_name, strnlen( char_name, NAME_LENGTH - 1 ) );

	if( Sql_Query( mmysql_handle,
			"SELECT `c`.`char_id`,`c`.`account_id`,`c`.`name`,`l`.`user_id` FROM `char` AS `c` "
			"JOIN `login` AS `l` ON `l`.`account_id` = `c`.`account_id` WHERE `c`.`name` = '%s' LIMIT 1",
			escaped_name ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return ARMORY_FAIL;
	}

	bool found = false;

	if( Sql_NextRow( mmysql_handle ) == SQL_SUCCESS ){
		char* data[4] = {};

		found = true;

		for( size_t i = 0; i < 4; i++ ){
			if( Sql_GetData( mmysql_handle, i, &data[i], nullptr ) != SQL_SUCCESS || data[i] == nullptr ){
				found = false;
			}
		}

		if( found ){
			target.char_id = static_cast<uint32>( strtoul( data[0], nullptr, 10 ) );
			target.account_id = static_cast<uint32>( strtoul( data[1], nullptr, 10 ) );
			safestrncpy( target.name, data[2], sizeof( target.name ) );
			target.user_id = static_cast<uint32>( strtoul( data[3], nullptr, 10 ) );
		}
	}

	Sql_FreeResult( mmysql_handle );

	if( !found ){
		return ARMORY_NO_PIECE;
	}

	return target.user_id != 0 ? ARMORY_OK : ARMORY_NO_ACCOUNT;
}

e_armory_result armory_staff_list( map_session_data* staff, const s_armory_staff_target& target,
	std::vector<s_armory_piece>& pieces, std::vector<s_armory_set>& sets, uint32& holder_account ){
	nullpo_retr( ARMORY_FAIL, staff );

	sets.clear();
	holder_account = armory_holder_of( target.user_id );

	const e_armory_result result = armory_list_user( target.user_id, pieces, false );

	if( result != ARMORY_OK ){
		return result;
	}

	if( armory_set_read( target.user_id, 0, sets ) == ARMORY_READ_ERROR ){
		sets.clear();
		return ARMORY_FAIL;
	}

	c_armory_log_scope scope;

	armory_log_staff( staff, ARMORY_LOG_STAFF_LIST, target, static_cast<uint32>( pieces.size() ), static_cast<uint32>( sets.size() ) );

	return ARMORY_OK;
}

e_armory_result armory_staff_log( map_session_data* staff, const s_armory_staff_target& target, uint16 limit, std::vector<std::string>& lines ){
	nullpo_retr( ARMORY_FAIL, staff );

	lines.clear();

	if( target.user_id == 0 ){
		return ARMORY_NO_ACCOUNT;
	}

	if( Sql_Query( mmysql_handle,
			"SELECT `id`,`time`,`action`,`cause`,`char_name`,`account_id`,`piece_no`,`nameid`,`refine`,`unique_id`,"
			"`set_no`,`slot`,`detail`,`amount`,`amount_left` FROM `armory_log` WHERE `user_id` = '%u' ORDER BY `id` DESC LIMIT %u",
			target.user_id, static_cast<uint32>( limit ) ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return ARMORY_FAIL;
	}

	static const size_t LOG_LINE_COLUMNS = 15;

	while( Sql_NextRow( mmysql_handle ) == SQL_SUCCESS ){
		const char* data[LOG_LINE_COLUMNS];

		for( size_t i = 0; i < LOG_LINE_COLUMNS; i++ ){
			char* field = nullptr;

			data[i] = Sql_GetData( mmysql_handle, i, &field, nullptr ) == SQL_SUCCESS && field != nullptr ? field : "?";
		}

		const uint32 cause = static_cast<uint32>( strtoul( data[3], nullptr, 10 ) );
		char line[CHAT_SIZE_MAX];

		safesnprintf( line, sizeof( line ), "#%s %s %s%s%s par %s (%s) : piece %s, objet %s +%s, uid %s, set %s, place %s, detail %s, %s/%s",
			data[0], data[1], armory_log_action_name( static_cast<uint32>( strtoul( data[2], nullptr, 10 ) ) ),
			cause != 0 ? " <- " : "", cause != 0 ? armory_log_action_name( cause ) : "",
			data[4], data[5], data[6], data[7], data[8], data[9], data[10], data[11], data[12], data[13], data[14] );
		lines.emplace_back( line );
	}

	Sql_FreeResult( mmysql_handle );

	c_armory_log_scope scope;

	armory_log_staff( staff, ARMORY_LOG_STAFF_LOG, target, static_cast<uint32>( lines.size() ) );

	return ARMORY_OK;
}

e_armory_result armory_staff_transits( map_session_data* staff, const s_armory_staff_target& target, std::vector<std::string>& lines, uint32& rearmed ){
	nullpo_retr( ARMORY_FAIL, staff );

	lines.clear();
	rearmed = 0;

	if( target.user_id == 0 ){
		return ARMORY_NO_ACCOUNT;
	}

	// Le personnage dont le sac tranche, s'il existe encore, et le compte
	// Moonlight auquel son compte de jeu est lié aujourd'hui.
	if( Sql_Query( mmysql_handle,
			"SELECT `p`.`piece_no`,`p`.`state`,`p`.`nameid`,`p`.`refine`,`p`.`unique_id`,`p`.`holder_account`,`p`.`holder_char`,`p`.`moved_at`,"
			"COALESCE(`c`.`name`,''),(`c`.`char_id` IS NOT NULL),COALESCE(`l`.`user_id`,0) "
			"FROM `armory_piece` AS `p` LEFT JOIN `char` AS `c` ON `c`.`char_id` = `p`.`holder_char` "
			"LEFT JOIN `login` AS `l` ON `l`.`account_id` = `c`.`account_id` "
			"WHERE `p`.`user_id` = '%u' AND `p`.`state` IN ('%u','%u','%u','%u') ORDER BY `p`.`piece_no` ASC",
			target.user_id, static_cast<uint32>( ARMORY_PIECE_LEAVING ), static_cast<uint32>( ARMORY_PIECE_ENTERING ),
			static_cast<uint32>( ARMORY_PIECE_HELD_LEAVING ), static_cast<uint32>( ARMORY_PIECE_HELD_ENTERING ) ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return ARMORY_FAIL;
	}

	static const size_t TRANSIT_LINE_COLUMNS = 11;
	std::unordered_set<uint32> rearmed_chars;
	const char* const by_hand = "a trancher (@armoryadmin tobag|toarmory <no> <perso>)";

	while( Sql_NextRow( mmysql_handle ) == SQL_SUCCESS ){
		const char* data[TRANSIT_LINE_COLUMNS];

		for( size_t i = 0; i < TRANSIT_LINE_COLUMNS; i++ ){
			char* field = nullptr;

			data[i] = Sql_GetData( mmysql_handle, i, &field, nullptr ) == SQL_SUCCESS && field != nullptr ? field : "0";
		}

		const uint32 piece_no = static_cast<uint32>( strtoul( data[0], nullptr, 10 ) );
		const uint32 state = static_cast<uint32>( strtoul( data[1], nullptr, 10 ) );
		const uint32 holder_account = static_cast<uint32>( strtoul( data[5], nullptr, 10 ) );
		const uint32 holder_char = static_cast<uint32>( strtoul( data[6], nullptr, 10 ) );
		const bool exists = data[9][0] == '1';
		const bool is_held = state == ARMORY_PIECE_HELD_LEAVING || state == ARMORY_PIECE_HELD_ENTERING;
		const bool is_leaving = state == ARMORY_PIECE_LEAVING || state == ARMORY_PIECE_HELD_LEAVING;
		const auto stranded = armory_stranded.find( holder_char );
		const auto gone = armory_gone_ids.find( strtoull( data[4], nullptr, 10 ) );
		const bool is_online = map_charid2sd( holder_char ) != nullptr;
		const bool in_memory = armory_transit_holds( holder_char, target.user_id, piece_no );
		std::string fate;

		if( !exists ){
			fate = std::string( "personnage supprime : " ) + by_hand;
		}else if( is_held ){
			fate = std::string( "laissee a trancher : " ) + by_hand;
		}else if( in_memory && ( is_online || armory_saves_in_flight.count( holder_account ) != 0 ) ){
			fate = "se leve a l'accuse de sa sauvegarde";
		}else if( in_memory || ( stranded != armory_stranded.end() && stranded->second.count( target.user_id ) != 0 ) ){
			fate = "resolu a son prochain chargement";
		}else if( !is_online ){
			// Écrite hors du map-server : ce qu'un démarrage en ferait.
			fate = "rearme, resolu a son prochain chargement";
			armory_stranded[holder_char].insert( target.user_id );
			rearmed_chars.insert( holder_char );
		}else{
			fate = std::string( "en ligne sans transit en memoire : " ) + by_hand;
		}

		if( gone != armory_gone_ids.end() && gone->second.user_id == target.user_id && gone->second.piece_no == piece_no ){
			fate += " ; partie du sac par une autre voie";
		}

		char line[CHAT_SIZE_MAX];

		safesnprintf( line, sizeof( line ), "#%s %s-%s objet %s +%s uid %s, sac de %s (%s/%s, compte Moonlight %s), depuis %s : %s",
			data[0], is_held ? "bloque" : "transit", is_leaving ? "retrait" : "depot",
			data[2], data[3], data[4], data[8], data[5], data[6], data[10], data[7], fate.c_str() );
		lines.emplace_back( line );
	}

	Sql_FreeResult( mmysql_handle );

	rearmed = static_cast<uint32>( rearmed_chars.size() );

	c_armory_log_scope scope;

	armory_log_staff( staff, ARMORY_LOG_STAFF_TRANSITS, target, static_cast<uint32>( lines.size() ), rearmed );

	return ARMORY_OK;
}

/**
 * Cet identifiant existe-t-il hors de l'armurerie, sur QUELQUE OBJET que ce
 * soit ? Chez un joueur en jeu (sac, chariot, coffres ouverts), ou dans ce que
 * les serveurs ont sauvegardé. Les tables n'ont pas d'index sur l'identifiant :
 * chacune est balayée, ce qui ne se paie que pour un geste du staff.
 *
 * @param where reçoit où il a été trouvé ; vide s'il n'existe nulle part
 * @return faux si la base échoue
 */
static bool armory_unique_id_exists( uint64 unique_id, std::string& where ){
	where.clear();

	if( unique_id == 0 ){
		return true;
	}

	struct s_mapiterator* iter = mapit_getallusers();

	for( map_session_data* sd = static_cast<map_session_data*>( mapit_first( iter ) ); mapit_exists( iter ); sd = static_cast<map_session_data*>( mapit_next( iter ) ) ){
		if( armory_find_held( sd, unique_id ) != ARMORY_HELD_NOWHERE ){
			where = std::string( "en jeu, chez " ) + sd->status.name;
			break;
		}
	}

	mapit_free( iter );

	if( !where.empty() ){
		return true;
	}

	// Les coffres de compte vivent dans les tables que nomme inter_server.yml.
	std::vector<std::string> tables = { "inventory", "cart_inventory", "guild_storage", "mail_attachments", "auction" };

	for( const auto& entry : storage_db ){
		if( std::find( tables.begin(), tables.end(), entry.second->table ) == tables.end() ){
			tables.emplace_back( entry.second->table );
		}
	}

	for( const std::string& table : tables ){
		uint32 count = 0;

		if( !armory_query_uint( ( std::string( "SELECT COUNT(*) FROM `" ) + table + "` WHERE `unique_id` = '" + std::to_string( unique_id ) + "'" ).c_str(), count ) ){
			return false;
		}

		if( count != 0 ){
			where = std::string( "table " ) + table;
			return true;
		}
	}

	return true;
}

e_armory_result armory_staff_settle( map_session_data* staff, const s_armory_staff_target& target, uint32 piece_no, bool to_bag, std::string& why ){
	nullpo_retr( ARMORY_FAIL, staff );

	why.clear();

	if( target.user_id == 0 ){
		return ARMORY_NO_ACCOUNT;
	}

	s_armory_piece row = {};

	switch( armory_select_one( target.user_id, "piece_no", piece_no, row ) ){
		case ARMORY_READ_FOUND:
			break;
		case ARMORY_READ_NONE:
			return ARMORY_NO_PIECE;
		default:
			return ARMORY_FAIL;
	}

	if( !armory_is_unsettled( row.state ) ){
		return row.state == ARMORY_PIECE_STORED ? ARMORY_ALREADY_STORED : ARMORY_PIECE_AWAY;
	}

	// Comme la restitution : sans char-server, ou pendant qu'un compte entre ou
	// sort, ce que les tables disent d'un sac n'est pas ce qui va s'y écrire.
	if( !chrif_isconnected() ){
		why = "le char-server est absent";
		return ARMORY_UNAVAILABLE;
	}

	if( row.holder_account != 0 && chrif_search( row.holder_account ) != nullptr ){
		why = "une connexion ou une deconnexion de son compte de jeu est en cours";
		return ARMORY_BUSY;
	}

	uint32 exists = 0;

	if( !armory_query_uint( ( "SELECT COUNT(*) FROM `char` WHERE `char_id` = '" + std::to_string( row.holder_char ) + "'" ).c_str(), exists ) ){
		return ARMORY_FAIL;
	}

	const bool in_memory = armory_transit_holds( row.holder_char, target.user_id, piece_no );

	if( exists != 0 ){
		// Ce qui se lèvera ou se résoudra seul ne se tranche pas : le trancher
		// dirait deux fois où est la pièce.
		if( in_memory ){
			why = "un transit en memoire la porte, il se leve ou se resout seul";
			return ARMORY_BUSY;
		}

		if( armory_saves_in_flight.count( row.holder_account ) != 0 ){
			why = "une sauvegarde du sac de son compte de jeu est en vol";
			return ARMORY_BUSY;
		}

		if( armory_in_transit( row.state ) && map_charid2sd( row.holder_char ) == nullptr ){
			armory_stranded[row.holder_char].insert( target.user_id );
			why = "elle se resout seule au prochain chargement de son personnage";
			return ARMORY_BUSY;
		}

	}

	// « Rangée » ne se dit pas tant que l'identifiant existe hors de
	// l'armurerie, même sur un autre objet : la ligne redeviendrait une pièce
	// à reprendre, à côté de celui qui le porte.
	if( !to_bag ){
		std::string where;

		if( !armory_unique_id_exists( row.item.unique_id, where ) ){
			return ARMORY_FAIL;
		}

		if( !where.empty() ){
			why = "son identifiant existe encore hors de l'armurerie (" + where + ")";
			return ARMORY_PIECE_AWAY;
		}
	}

	if( exists == 0 && in_memory ){
		// Le personnage n'existe plus : son transit en mémoire ne se lèvera pas.
		armory_transit_forget( row.holder_char, target.user_id, piece_no );
	}

	c_armory_log_scope scope;

	// Vers le sac : la ligne dit « sortie », chez le personnage qu'elle nommait.
	if( Sql_Query( mmysql_handle,
			"UPDATE `armory_piece` SET `state`='%u',`holder_account`='%u',`holder_char`='%u',`moved_at`=NOW() "
			"WHERE `user_id`='%u' AND `piece_no`='%u' AND `state`='%u' AND `holder_char`='%u'",
			static_cast<uint32>( to_bag ? ARMORY_PIECE_OUT : ARMORY_PIECE_STORED ),
			to_bag ? row.holder_account : 0, to_bag ? row.holder_char : 0,
			target.user_id, piece_no, static_cast<uint32>( row.state ), row.holder_char ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return ARMORY_FAIL;
	}

	if( Sql_NumRowsAffected( mmysql_handle ) == 0 ){
		return ARMORY_FAIL; // la ligne a changé depuis sa lecture
	}

	armory_gone_ids.erase( row.item.unique_id );
	// Les lignes qui suivent sont du geste du staff : le joueur les lit sans son nom.
	armory_log_context( ARMORY_LOG_STAFF_SETTLE );

	s_armory_log_line line( ARMORY_LOG_STAFF_SETTLE );

	line.user_id = target.user_id;
	line.target_account_id = row.holder_account;
	line.target_char_id = row.holder_char;
	line.piece_no = piece_no;
	line.item = &row.item;
	line.detail = static_cast<int32>( row.state );
	line.amount = to_bag ? 1 : 0;
	line.first = true;
	armory_log_push( staff, line );

	if( to_bag && armory_drop_unlisted_row( target.user_id, piece_no ) ){
		s_armory_log_line dropped( ARMORY_LOG_ROW_DROPPED );

		dropped.user_id = target.user_id;
		dropped.piece_no = piece_no;
		armory_log_push( staff, dropped );
	}

	if( !to_bag ){
		armory_look_open_settled( target.user_id, row.item.nameid );
	}

	ShowInfo( "armory_staff_settle: piece %u of user %u (unique_id %" PRIu64 ", item %u, state %u, char %u) settled %s by account %u, char %u.\n",
		piece_no, target.user_id, row.item.unique_id, row.item.nameid, static_cast<uint32>( row.state ), row.holder_char,
		to_bag ? "as OUT" : "as STORED", staff->status.account_id, staff->status.char_id );

	return ARMORY_OK;
}

/// La liste `'a','b',…` des numéros de `piece_nos[first, first + count)`.
static std::string armory_piece_no_list( const std::vector<uint32>& piece_nos, size_t first, size_t count ){
	std::string list;

	for( size_t i = 0; i < count; i++ ){
		list += i == 0 ? "'" : ",'";
		list += std::to_string( piece_nos[first + i] );
		list += '\'';
	}

	return list;
}

e_armory_result armory_staff_restore( map_session_data* staff, const s_armory_staff_target& target, uint32& restored, uint32& left ){
	nullpo_retr( ARMORY_FAIL, staff );

	restored = 0;
	left = 0;

	if( target.user_id == 0 || target.account_id == 0 ){
		return ARMORY_NO_ACCOUNT;
	}

	// Personne ne tient l'armurerie, et le compte de jeu qui reçoit est hors
	// ligne : son storage en mémoire écraserait ce qui s'écrit ici.
	if( armory_holder_of( target.user_id ) != 0 ){
		return ARMORY_IN_USE;
	}

	if( map_id2sd( target.account_id ) != nullptr ){
		return ARMORY_BUSY;
	}

	// Sans char-server, la sauvegarde de sortie du compte attend d'être
	// renvoyée ; et tant que sa déconnexion n'est pas close, elle peut encore
	// arriver : l'une comme l'autre écraserait les pièces rendues ici.
	if( !chrif_isconnected() ){
		return ARMORY_UNAVAILABLE;
	}

	if( chrif_search( target.account_id ) != nullptr ){
		return ARMORY_BUSY;
	}

	const std::string account = std::to_string( target.account_id );
	const std::string user = std::to_string( target.user_id );
	uint32 online = 0;
	uint32 storage_count = 0;

	if( !armory_query_uint( ( "SELECT COUNT(*) FROM `char` WHERE `account_id` = '" + account + "' AND `online` <> 0" ).c_str(), online ) ||
		!armory_query_uint( ( "SELECT COUNT(*) FROM `storage` WHERE `account_id` = '" + account + "'" ).c_str(), storage_count ) ){
		return ARMORY_FAIL;
	}

	if( online != 0 ){
		return ARMORY_BUSY;
	}

	// La restitution tient à sa transaction : sur un moteur qui n'en a pas, un
	// retour en arrière laisserait les pièces au storage ET rangées.
	uint32 transactional = 0;

	if( !armory_query_uint( "SELECT COUNT(*) FROM `information_schema`.`TABLES` WHERE `TABLE_SCHEMA` = DATABASE() "
			"AND `TABLE_NAME` IN ('storage','armory_piece') AND `ENGINE` = 'InnoDB'", transactional ) ){
		return ARMORY_FAIL;
	}

	if( transactional != 2 ){
		ShowError( "armory_staff_restore: refused, `storage` and `armory_piece` must both be InnoDB tables: a rollback would leave the pieces in both places.\n" );
		return ARMORY_UNAVAILABLE;
	}

	std::vector<s_armory_piece> pieces;
	e_armory_result result = armory_list_user( target.user_id, pieces, false );

	if( result != ARMORY_OK ){
		return result;
	}

	// Les pièces qu'un set cite gardent leur ligne, sortie ; les autres la perdent.
	std::unordered_set<uint32> cited;

	if( Sql_Query( mmysql_handle, "SELECT DISTINCT `piece_no` FROM `armory_set_slot` WHERE `user_id` = '%u'", target.user_id ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return ARMORY_FAIL;
	}

	while( Sql_NextRow( mmysql_handle ) == SQL_SUCCESS ){
		char* data = nullptr;

		if( Sql_GetData( mmysql_handle, 0, &data, nullptr ) == SQL_SUCCESS && data != nullptr ){
			cited.insert( static_cast<uint32>( strtoul( data, nullptr, 10 ) ) );
		}
	}

	Sql_FreeResult( mmysql_handle );

	// Ce qui tient au storage part, par numéro croissant ; le reste demeure rangé.
	// Le plafond est celui que tout compte de jeu a, hors ligne compris : un
	// avantage qui l'élève ne se lit que sur une session.
	const uint32 storage_max = static_cast<uint32>( MIN_STORAGE );
	const uint32 room = storage_count < storage_max ? storage_max - storage_count : 0;
	std::vector<uint32> kept_rows;    // rendues, ligne gardée sortie
	std::vector<uint32> dropped_rows; // rendues, ligne supprimée
	std::vector<const s_armory_piece*> moved;

	for( const s_armory_piece& piece : pieces ){
		if( piece.state != ARMORY_PIECE_STORED ){
			// Une pièce en transit n'est rendue à personne : son sort n'est
			// pas tranché. Elle reste, et se compte.
			if( armory_is_unsettled( piece.state ) ){
				left++;
			}

			continue;
		}

		if( moved.size() >= room ){
			left++;
			continue;
		}

		moved.push_back( &piece );
		( cited.count( piece.piece_no ) != 0 ? kept_rows : dropped_rows ).push_back( piece.piece_no );
	}

	c_armory_log_scope scope;

	if( moved.empty() ){
		armory_log_staff( staff, ARMORY_LOG_STAFF_RESTORE, target, 0, left );
		return ARMORY_OK;
	}

	// Une restitution qui échoue laisse sa ligne : `detail` dit qu'elle est
	// d'une restitution, `amount` combien de pièces elle visait.
	auto log_failure = [&]( e_armory_log_action action ){
		s_armory_log_line line( action );

		line.user_id = target.user_id;
		line.target_account_id = target.account_id;
		line.target_char_id = target.char_id;
		line.detail = ARMORY_LOG_STAFF_RESTORE;
		line.amount = static_cast<uint32>( moved.size() );
		armory_log_push( staff, line );
	};

	// UNE transaction : le storage gagne les pièces et l'armurerie les perd, ou
	// rien ne bouge. Une reconnexion à la base en cours de route valide seule ce
	// qui précède et oublie la transaction : chaque requête exige donc un
	// témoin de session, qu'une connexion neuve n'a pas.
	const std::string token = std::to_string( staff->status.char_id ) + "." + std::to_string( static_cast<uint32>( gettick() ) );
	const std::string witness = " AND @armory_restore = '" + token + "'";
	const std::string stored = std::to_string( static_cast<uint32>( ARMORY_PIECE_STORED ) );
	bool whole = armory_exec( "SET @armory_restore = '" + token + "'" ) >= 0 && armory_exec( "START TRANSACTION" ) >= 0;

	for( const std::vector<uint32>* piece_nos : { &kept_rows, &dropped_rows } ){
		for( size_t first = 0; whole && first < piece_nos->size(); first += ARMORY_RESTORE_ROWS_PER_QUERY ){
			const size_t count = std::min( ARMORY_RESTORE_ROWS_PER_QUERY, piece_nos->size() - first );
			const std::string where = " WHERE `user_id` = '" + user + "' AND `piece_no` IN (" + armory_piece_no_list( *piece_nos, first, count ) +
				") AND `state` = '" + stored + "'" + witness;

			// Le storage reçoit la ligne telle que la base la tient.
			whole = armory_exec( std::string( "INSERT INTO `storage` (" ) + ARMORY_RESTORE_STORAGE_COLUMNS + ") SELECT '" + account + "'," +
				ARMORY_RESTORE_PIECE_COLUMNS + " FROM `armory_piece`" + where ) == static_cast<int64>( count );

			if( !whole ){
				break;
			}

			if( piece_nos == &kept_rows ){
				whole = armory_exec( "UPDATE `armory_piece` SET `state` = '" + std::to_string( static_cast<uint32>( ARMORY_PIECE_OUT ) ) +
					"',`holder_account` = '" + account + "',`holder_char` = '0',`moved_at` = NOW()" + where ) == static_cast<int64>( count );
			}else{
				whole = armory_exec( "DELETE FROM `armory_piece`" + where ) == static_cast<int64>( count );
			}
		}
	}

	if( !whole ){
		armory_exec( "ROLLBACK" );
		armory_exec( "SET @armory_restore = NULL" );
		ShowError( "armory_staff_restore: the restore of user %u to account %u was rolled back: a row changed underneath, or the connection was lost.\n",
			target.user_id, target.account_id );
		log_failure( ARMORY_LOG_CHANGED_UNDER );
		return ARMORY_FAIL;
	}

	if( armory_exec( "COMMIT" ) < 0 ){
		// La validation a pu passer sans que sa réponse revienne : la base dit
		// ce qu'il en est. Une première pièce encore rangée : rien n'a eu lieu.
		uint32 still_stored = 0;

		armory_exec( "ROLLBACK" );
		armory_exec( "SET @armory_restore = NULL" );

		if( !armory_query_uint( ( "SELECT COUNT(*) FROM `armory_piece` WHERE `user_id` = '" + user + "' AND `piece_no` = '" +
				std::to_string( moved.front()->piece_no ) + "' AND `state` = '" + stored + "'" ).c_str(), still_stored ) ){
			ShowError( "armory_staff_restore: UNKNOWN STATE for user %u, account %u: the commit failed and the result could not be read back. Check `armory_piece` and `storage` by hand.\n",
				target.user_id, target.account_id );
			log_failure( ARMORY_LOG_UNKNOWN_STATE );
			return ARMORY_FAIL;
		}

		if( still_stored != 0 ){
			log_failure( ARMORY_LOG_CHANGED_UNDER );
			return ARMORY_FAIL;
		}

		ShowWarning( "armory_staff_restore: the commit of user %u reported an error but took place.\n", target.user_id );
	}else{
		armory_exec( "SET @armory_restore = NULL" );
	}

	restored = static_cast<uint32>( moved.size() );
	armory_log_staff( staff, ARMORY_LOG_STAFF_RESTORE, target, restored, left );
	armory_log_context( ARMORY_LOG_STAFF_RESTORE );

	for( const s_armory_piece* piece : moved ){
		s_armory_log_line line( ARMORY_LOG_STAFF_RESTORED );

		line.user_id = target.user_id;
		line.target_account_id = target.account_id;
		line.target_char_id = target.char_id;
		line.piece_no = piece->piece_no;
		line.item = &piece->item;
		line.detail = cited.count( piece->piece_no ) != 0 ? 1 : 0;
		armory_log_push( staff, line );
	}

	ShowInfo( "armory_staff_restore: %u piece(s) of user %u given back to the storage of account %u by account %u, char %u (%u left).\n",
		restored, target.user_id, target.account_id, staff->status.account_id, staff->status.char_id, left );

	return ARMORY_OK;
}

/* ------------------------------------------------------------------------- *
 * La collection de looks
 * ------------------------------------------------------------------------- */

/// La table `armory_look` n'existe pas : la collection est fermée pour la séance.
static bool armory_look_disabled = false;

/// Le costume -> le rang de son look dans le catalogue. Rempli avec lui.
static std::unordered_map<t_itemid, uint32> armory_look_rank_of;

bool armory_look_enabled( void ){
	return !armory_disabled && !armory_look_disabled;
}

/// Les colonnes d'identifiant que le module écrit : un type plus étroit qu'un
/// entier de 32 bits non signé les tronquerait sans erreur sous `INSERT IGNORE`.
static const char* const ARMORY_LOOK_ID_COLUMNS[] = { "user_id", "nameid", "account_id", "char_id" };

/// Un type de colonne qui tient un identifiant de 32 bits non signé.
static bool armory_look_id_type( std::string type ){
	std::transform( type.begin(), type.end(), type.begin(), []( unsigned char c ){ return static_cast<char>( std::tolower( c ) ); } );

	const std::string base = type.substr( 0, type.find_first_of( "( " ) );

	return base == "bigint" || ( base == "int" && type.find( "unsigned" ) != std::string::npos );
}

/**
 * La table tient-elle ce dont le module dépend, que les colonnes seules ne
 * disent pas ? Sa seule clé unique est (`user_id`,`nameid`) : c'est elle qui
 * fait d'un `INSERT IGNORE` « une ligne par costume et par compte Moonlight »,
 * et le compte des lignes qu'il touche. Ses identifiants tiennent sur 32 bits
 * non signés. Lu sans rien écrire.
 * @param why reçoit ce qui manque
 */
static bool armory_look_schema_holds( std::string& why ){
	std::map<std::string, std::set<std::string>> unique_keys;

	if( Sql_QueryStr( mmysql_handle, "SHOW INDEX FROM `armory_look`" ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		why = "its keys cannot be read";
		return false;
	}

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

	const std::set<std::string> key = { "user_id", "nameid" };

	if( unique_keys.empty() ){
		why = "no unique key on (user_id, nameid)";
		return false;
	}

	for( const auto& unique_key : unique_keys ){
		if( unique_key.second != key ){
			why = "the unique key `" + unique_key.first + "` is not exactly (user_id, nameid)";
			return false;
		}
	}

	std::map<std::string, std::string> types;

	if( Sql_QueryStr( mmysql_handle, "SHOW COLUMNS FROM `armory_look`" ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		why = "its columns cannot be read";
		return false;
	}

	// SHOW COLUMNS : Field, Type, ...
	while( Sql_NextRow( mmysql_handle ) == SQL_SUCCESS ){
		char* field = nullptr;
		char* type = nullptr;

		if( Sql_GetData( mmysql_handle, 0, &field, nullptr ) == SQL_SUCCESS && field != nullptr &&
			Sql_GetData( mmysql_handle, 1, &type, nullptr ) == SQL_SUCCESS && type != nullptr ){
			types[field] = type;
		}
	}

	Sql_FreeResult( mmysql_handle );

	for( const char* column : ARMORY_LOOK_ID_COLUMNS ){
		const auto found = types.find( column );

		if( found == types.end() || !armory_look_id_type( found->second ) ){
			why = std::string( "the column `" ) + column + "` does not hold an unsigned 32-bit id";
			return false;
		}
	}

	return true;
}

static void armory_look_init(){
	armory_look_disabled = false;
	add_timer_func_list( armory_look_catchup_timer, "armory_look_catchup_timer" );

	// Les colonnes que le module lit et écrit, nommées une à une, puis une
	// écriture qui ne pose aucune ligne : un schéma d'une autre forme ou un
	// droit d'écriture manquant ferment la collection au lieu de la laisser
	// s'annoncer ouverte.
	const bool readable = Sql_QueryStr( mmysql_handle, "SELECT `user_id`,`nameid`,`unlocked_at`,`account_id`,`char_id` FROM `armory_look` LIMIT 0" ) == SQL_SUCCESS;

	if( readable ){
		Sql_FreeResult( mmysql_handle );
	}

	if( !readable || Sql_QueryStr( mmysql_handle, "INSERT IGNORE INTO `armory_look` (`user_id`,`nameid`,`account_id`,`char_id`) "
			"SELECT `user_id`,`nameid`,`account_id`,`char_id` FROM `armory_look` WHERE 1=0" ) != SQL_SUCCESS ){
		const uint32 code = Sql_GetError( mmysql_handle );

		Sql_ShowDebug( mmysql_handle );
		armory_look_disabled = true;

		if( code == ARMORY_SQL_NO_SUCH_TABLE ){
			ShowWarning( "armory: the table `armory_look` does not exist (sql-files/armory_look.sql): the look collection is CLOSED for this run.\n" );
		}else{
			ShowError( "armory: the table `armory_look` does not have the columns of sql-files/armory_look.sql, or cannot be written (error %u): the look collection is CLOSED for this run.\n", code );
		}

		return;
	}

	std::string why;

	if( !armory_look_schema_holds( why ) ){
		armory_look_disabled = true;
		ShowError( "armory: the table `armory_look` is not the one of sql-files/armory_look.sql (%s): the look collection is CLOSED for this run.\n", why.c_str() );
		return;
	}

	armory_look_catalog();
}

const std::vector<s_armory_look>& armory_look_catalog( void ){
	static std::vector<s_armory_look> catalog;
	static bool built = false;

	if( built ){
		return catalog;
	}

	built = true;

	// Ce que la boutique de votes vend, tous onglets confondus. Elle est chargée
	// avant l'armurerie (do_init_cashshop, puis do_init_armory).
	std::unordered_set<t_itemid> sold;

	for( const auto& entry : cash_shop_db ){
		for( const std::shared_ptr<s_cash_item>& cash_item : entry.second->items ){
			sold.insert( cash_item->nameid );
		}
	}

	// Les costumes qui partagent un sprite, coiffes et capes à part. Un costume
	// sans sprite ne partage rien : il fait son groupe.
	struct s_group {
		bool garment;
		uint16 look;
		std::vector<t_itemid> items;
		t_itemid representative; ///< le plus petit costume vendu du groupe ; 0 : aucun n'est vendu
	};

	std::vector<s_group> groups;
	std::map<std::pair<bool, uint16>, size_t> group_of;
	// Les costumes de la base d'objets, et ceux que le storage refuse : le
	// catalogue tient la différence, que le démarrage dit.
	size_t costumes = 0;
	size_t unstorable = 0;

	for( const auto& entry : item_db ){
		const std::shared_ptr<item_data>& idata = entry.second;

		// La définition du plafond des costumes : le catalogue ne connaît pas
		// d'autres costumes que ceux que ce plafond compte.
		if( !armory_is_costume( idata.get() ) ){
			continue;
		}

		costumes++;

		// Un costume que sa fiche interdit de déposer n'entre jamais à
		// l'armurerie (armory_check_item) : il n'ouvrirait rien, et un look dont
		// il serait le seul objet ne s'ouvrirait jamais. Une location ou une
		// pièce liée sont des états de l'EXEMPLAIRE, que la fiche ne dit pas.
		if( idata->flag.trade_restriction.storage ){
			unstorable++;
			continue;
		}

		// Une coiffe de costume se porte à l'étage qu'on veut : le catalogue ne
		// sait que « coiffe » ou « cape ».
		const bool garment = ( idata->equip & EQP_COSTUME_HELM ) == 0;
		uint16 look = 0;

		if( idata->look <= UINT16_MAX ){
			look = static_cast<uint16>( idata->look );
		}else{
			ShowWarning( "armory_look_catalog: the sprite %u of item %u does not fit the collection; the item is listed without a sprite.\n", idata->look, idata->nameid );
		}

		size_t index;

		if( look == 0 ){
			index = groups.size();
			groups.push_back( { garment, 0, {}, 0 } );
		}else{
			const auto found = group_of.find( { garment, look } );

			if( found != group_of.end() ){
				index = found->second;
			}else{
				index = groups.size();
				group_of[{ garment, look }] = index;
				groups.push_back( { garment, look, {}, 0 } );
			}
		}

		s_group& group = groups[index];

		group.items.push_back( idata->nameid );

		if( sold.count( idata->nameid ) != 0 && ( group.representative == 0 || idata->nameid < group.representative ) ){
			group.representative = idata->nameid;
		}
	}

	// Un groupe dont aucun costume n'est vendu n'est pas un look : ses costumes
	// se rangent sans rien ouvrir.
	size_t sold_costumes = 0;
	size_t other_costumes = 0;
	size_t closed_costumes = 0;

	for( const s_group& group : groups ){
		if( group.representative == 0 ){
			closed_costumes += group.items.size();
			continue;
		}

		for( const t_itemid nameid : group.items ){
			if( sold.count( nameid ) != 0 ){
				sold_costumes++;
			}else{
				other_costumes++;
			}
		}
	}

	// Un album vide se dit : une boutique pas encore chargée, ou qui ne vend
	// plus aucun costume, le viderait sans bruit.
	if( sold_costumes == 0 ){
		ShowWarning( "armory_look_catalog: the vote shop (%lu item(s) on sale) sells no costume that the storage accepts: the look collection is EMPTY for this run.\n",
			static_cast<unsigned long>( sold.size() ) );
	}

	groups.erase( std::remove_if( groups.begin(), groups.end(), []( const s_group& group ){ return group.representative == 0; } ), groups.end() );

	// Le catalogue se range par représentant : item_db est une table de
	// hachage, son ordre changerait d'un démarrage à l'autre.
	std::sort( groups.begin(), groups.end(),
		[]( const s_group& a, const s_group& b ){ return a.representative < b.representative; } );

	// Le rang d'un look et les comptes du fil tiennent sur 16 bits.
	if( groups.size() > UINT16_MAX ){
		ShowWarning( "armory_look_catalog: %lu looks, only the first %u are collected.\n", static_cast<unsigned long>( groups.size() ), static_cast<uint32>( UINT16_MAX ) );
		groups.resize( UINT16_MAX );
	}

	for( const s_group& group : groups ){
		const uint32 rank = static_cast<uint32>( catalog.size() );

		catalog.push_back( { group.representative, group.look, group.garment } );

		for( const t_itemid nameid : group.items ){
			armory_look_rank_of[nameid] = rank;
		}
	}

	ShowStatus( "Armory: %lu looks to collect from the vote shop: %lu costumes it sells, %lu other costumes of their sprites, %lu costumes that open none "
		"(%lu in the item database, %lu that the storage refuses).\n",
		static_cast<unsigned long>( catalog.size() ), static_cast<unsigned long>( sold_costumes ), static_cast<unsigned long>( other_costumes ),
		static_cast<unsigned long>( closed_costumes ), static_cast<unsigned long>( costumes ), static_cast<unsigned long>( unstorable ) );

	return catalog;
}

/// Le rang du look de ce costume, ou faux s'il n'est pas de la collection.
static bool armory_look_rank( t_itemid nameid, uint32& rank ){
	armory_look_catalog();

	const auto found = armory_look_rank_of.find( nameid );

	if( found == armory_look_rank_of.end() ){
		return false;
	}

	rank = found->second;
	return true;
}

/// Le nombre de looks que ces costumes ouvrent.
static uint16 armory_look_count_of( const std::vector<t_itemid>& items ){
	std::unordered_set<uint32> ranks;
	uint32 rank;

	for( const t_itemid nameid : items ){
		if( armory_look_rank( nameid, rank ) ){
			ranks.insert( rank );
		}
	}

	return static_cast<uint16>( ranks.size() );
}

/// Une ligne de `armory_look` : le costume, et si c'est ce personnage qui l'a ouverte.
struct s_armory_look_row {
	t_itemid nameid;
	bool by_me;
};

/// Lit les lignes du compte Moonlight, par nameid croissant. Un costume sorti
/// de la base d'objets garde sa ligne en base ; il n'est ni lu ni compté.
static bool armory_look_read( uint32 user_id, uint32 account_id, uint32 char_id, std::vector<s_armory_look_row>& rows ){
	rows.clear();

	if( Sql_Query( mmysql_handle, "SELECT `nameid`,(`account_id`='%u' AND `char_id`='%u') FROM `armory_look` WHERE `user_id`='%u' ORDER BY `nameid` ASC",
			account_id, char_id, user_id ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return false;
	}

	bool complete = true;
	int32 fetched;

	while( ( fetched = Sql_NextRow( mmysql_handle ) ) == SQL_SUCCESS ){
		char* nameid_data = nullptr;
		char* mine_data = nullptr;

		if( Sql_GetData( mmysql_handle, 0, &nameid_data, nullptr ) != SQL_SUCCESS || nameid_data == nullptr ||
			Sql_GetData( mmysql_handle, 1, &mine_data, nullptr ) != SQL_SUCCESS || mine_data == nullptr ){
			complete = false;
			break;
		}

		const t_itemid nameid = static_cast<t_itemid>( strtoul( nameid_data, nullptr, 10 ) );
		uint32 rank;

		if( armory_look_rank( nameid, rank ) ){
			rows.push_back( { nameid, mine_data[0] == '1' } );
		}
	}

	if( fetched == SQL_ERROR ){
		Sql_ShowDebug( mmysql_handle );
		complete = false;
	}

	Sql_FreeResult( mmysql_handle );

	return complete;
}

bool armory_look_load( map_session_data* sd ){
	nullpo_retr( false, sd );

	if( !armory_look_enabled() || sd->status.user_id == 0 ){
		return true;
	}

	std::vector<s_armory_look_row> rows;

	if( !armory_look_read( sd->status.user_id, sd->status.account_id, sd->status.char_id, rows ) ){
		sd->state.armory_looks_stale = 1;
		return false;
	}

	sd->state.armory_looks_stale = 0;
	sd->armory_looks.clear();

	for( const s_armory_look_row& row : rows ){
		sd->armory_looks.push_back( row.nameid );
	}

	sd->armory_look_count = armory_look_count_of( sd->armory_looks );

	return true;
}

void armory_look_acquired( const map_session_data* sd, std::vector<bool>& acquired ){
	acquired.assign( armory_look_catalog().size(), false );

	if( sd == nullptr ){
		return;
	}

	uint32 rank;

	for( const t_itemid nameid : sd->armory_looks ){
		if( armory_look_rank( nameid, rank ) ){
			acquired[rank] = true;
		}
	}
}

e_armory_result armory_look_request( map_session_data* sd ){
	nullpo_retr( ARMORY_FAIL, sd );

	if( !armory_look_enabled() ){
		return ARMORY_UNAVAILABLE;
	}

	if( sd->status.user_id == 0 ){
		return ARMORY_NO_ACCOUNT;
	}

	if( !armory_is_open( sd ) ){
		return ARMORY_NOT_OPEN;
	}

	if( !armory_look_load( sd ) ){
		return ARMORY_FAIL;
	}

	// La liste qui part dit tout : ce que la session avait à annoncer y est.
	sd->state.armory_looks_known = 1;
	sd->armory_look_news.clear();
	achievement_update_objective( sd, AG_ARMORY_LOOK, 0 );

	return ARMORY_OK;
}

/// Un costume que le geste en cours a rangé.
struct s_armory_look_stored {
	uint32 piece_no;
	struct item item;
};

/// Les costumes que le geste en cours a rangés, et qui l'a fait.
static struct {
	map_session_data* sd = nullptr;
	std::vector<s_armory_look_stored> stored;
} armory_look_pending;

static void armory_look_note( map_session_data* sd, uint32 piece_no, const struct item& it ){
	uint32 rank;

	if( !armory_look_enabled() || !armory_look_rank( it.nameid, rank ) ){
		return;
	}

	if( armory_look_pending.sd != sd ){
		armory_look_pending.stored.clear();
		armory_look_pending.sd = sd;
	}

	armory_look_pending.stored.push_back( { piece_no, it } );
}

/**
 * Ouvre les looks des costumes que le geste vient de ranger : UN `INSERT
 * IGNORE` pour ceux que la session ne sait pas acquis, et aucune requête s'il
 * n'y en a pas.
 *
 * Les lignes touchées disent combien sont entrées. Si le compte diffère de
 * l'attendu, la session retardait sur la base (un autre compte de jeu du compte
 * Moonlight a rangé depuis sa dernière lecture) : une relecture dit lesquelles
 * sont de ce geste. Seul un look dont AUCUN costume n'avait de ligne avant le
 * geste est neuf : il laisse une ligne au journal et s'annonce au client.
 */
static void armory_look_commit(){
	if( armory_look_pending.stored.empty() ){
		return;
	}

	map_session_data* sd = armory_look_pending.sd;
	std::vector<s_armory_look_stored> stored;

	stored.swap( armory_look_pending.stored );
	armory_look_pending.sd = nullptr;

	if( sd == nullptr || sd->status.user_id == 0 ){
		return;
	}

	// Le compteur que les succès et les autres sessions du compte ont vu : ce
	// geste peut le faire grandir sans ouvrir de look à son nom, en apprenant
	// une ligne qu'une écriture ratée a pourtant posée, ou celles d'un autre
	// compte de jeu.
	const uint16 count_before = sd->armory_look_count;
	// Les succès se rangent au compte : une autre session du compte Moonlight
	// qui garderait l'ancien compteur le réécrirait en base à sa prochaine
	// sauvegarde. Elle relit, à chaque sortie du geste.
	const auto tell_others = [sd, count_before](){
		if( sd->armory_look_count > count_before ){
			armory_look_refresh_users( { sd->status.user_id }, sd );
		}
	};

	// Une lecture ou une écriture a échoué depuis la dernière lecture réussie :
	// le cache peut ignorer des lignes, et le compte des lignes écrites ne le
	// révélerait pas. La session relit d'abord ; si elle n'y parvient pas, le
	// geste relit après son écriture.
	if( sd->state.armory_looks_stale ){
		armory_look_refresh( sd, false );
	}

	std::vector<t_itemid> fresh;

	for( const s_armory_look_stored& piece : stored ){
		if( !std::binary_search( sd->armory_looks.begin(), sd->armory_looks.end(), piece.item.nameid ) &&
			std::find( fresh.begin(), fresh.end(), piece.item.nameid ) == fresh.end() ){
			fresh.push_back( piece.item.nameid );
		}
	}

	if( fresh.empty() ){
		tell_others();
		return;
	}

	std::string query = "INSERT IGNORE INTO `armory_look` (`user_id`,`nameid`,`account_id`,`char_id`) VALUES ";

	for( size_t i = 0; i < fresh.size(); i++ ){
		if( i != 0 ){
			query += ',';
		}

		query += "('" + std::to_string( sd->status.user_id ) + "','" + std::to_string( fresh[i] ) + "','" +
			std::to_string( sd->status.account_id ) + "','" + std::to_string( sd->status.char_id ) + "')";
	}

	const int64 written = armory_exec( query );

	// Un échec ne dit pas que rien n'est écrit : une réponse perdue laisse les
	// lignes en base et le cache sans elles. La session est périmée, son
	// prochain dépôt relira avant de se fier à ce qu'elle sait.
	if( written < 0 ){
		ShowError( "armory_look: the looks of %d costume(s) stored by user %u (account %u, char %u) could not be written. `@armoryadmin looks` opens them from the journal.\n",
			static_cast<int32>( fresh.size() ), sd->status.user_id, sd->status.account_id, sd->status.char_id );
		sd->state.armory_looks_stale = 1;
		tell_others();
		return;
	}

	// `before` : ce qui avait une ligne avant le geste ; `mine` : ce qu'il a écrit.
	std::vector<t_itemid> before = sd->armory_looks;
	std::vector<t_itemid> mine = fresh;

	if( static_cast<size_t>( written ) != fresh.size() || sd->state.armory_looks_stale ){
		std::vector<s_armory_look_row> rows;

		if( !armory_look_read( sd->status.user_id, sd->status.account_id, sd->status.char_id, rows ) ){
			ShowError( "armory_look: the looks of user %u could not be read back after a deposit (account %u, char %u); nothing is announced.\n",
				sd->status.user_id, sd->status.account_id, sd->status.char_id );
			sd->state.armory_looks_stale = 1;
			tell_others();
			return;
		}

		before.clear();
		mine.clear();

		for( const s_armory_look_row& row : rows ){
			const bool known = std::binary_search( sd->armory_looks.begin(), sd->armory_looks.end(), row.nameid );

			if( row.by_me && !known && std::find( fresh.begin(), fresh.end(), row.nameid ) != fresh.end() ){
				mine.push_back( row.nameid );
			}else{
				before.push_back( row.nameid );
			}
		}

		// Un cache périmé peut ignorer des lignes que ce personnage a écrites
		// avant le geste : s'il en trouve plus à son nom que le geste n'en a
		// écrit, rien ne dit lesquelles sont neuves, et rien ne s'annonce.
		if( mine.size() != static_cast<size_t>( written ) ){
			before.insert( before.end(), mine.begin(), mine.end() );
			mine.clear();
		}

		sd->state.armory_looks_stale = 0;
	}

	std::unordered_set<uint32> held;
	uint32 rank;

	for( const t_itemid nameid : before ){
		if( armory_look_rank( nameid, rank ) ){
			held.insert( rank );
		}
	}

	const std::vector<s_armory_look>& catalog = armory_look_catalog();

	for( const s_armory_look_stored& piece : stored ){
		if( std::find( mine.begin(), mine.end(), piece.item.nameid ) == mine.end() || !armory_look_rank( piece.item.nameid, rank ) ){
			continue;
		}

		if( !held.insert( rank ).second ){
			continue;
		}

		s_armory_log_line line( ARMORY_LOG_LOOK );

		line.piece_no = piece.piece_no;
		line.item = &piece.item;
		line.detail = static_cast<int32>( catalog[rank].nameid );
		armory_log_push( sd, line );

		sd->armory_look_news.push_back( catalog[rank].nameid );
	}

	before.insert( before.end(), mine.begin(), mine.end() );
	std::sort( before.begin(), before.end() );
	sd->armory_looks.swap( before );
	sd->armory_look_count = static_cast<uint16>( held.size() );

	if( sd->armory_look_count > count_before ){
		achievement_update_objective( sd, AG_ARMORY_LOOK, 0 );
	}

	tell_others();
}

/// Lit une colonne de costumes ; ne garde que ceux de la collection.
static bool armory_look_read_items( const std::string& query, std::set<t_itemid>& items ){
	if( Sql_QueryStr( mmysql_handle, query.c_str() ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return false;
	}

	bool complete = true;
	int32 fetched;

	while( ( fetched = Sql_NextRow( mmysql_handle ) ) == SQL_SUCCESS ){
		char* nameid_data = nullptr;

		if( Sql_GetData( mmysql_handle, 0, &nameid_data, nullptr ) != SQL_SUCCESS || nameid_data == nullptr ){
			complete = false;
			break;
		}

		const t_itemid nameid = static_cast<t_itemid>( strtoul( nameid_data, nullptr, 10 ) );
		uint32 rank;

		if( armory_look_rank( nameid, rank ) ){
			items.insert( nameid );
		}
	}

	if( fetched == SQL_ERROR ){
		Sql_ShowDebug( mmysql_handle );
		complete = false;
	}

	Sql_FreeResult( mmysql_handle );

	return complete;
}

/**
 * Lit une page du journal d'un compte Moonlight, après la ligne `after_id`, et
 * garde les costumes qu'il a déposés.
 *
 * La page compte ses lignes QUELLE QUE SOIT leur action : l'index
 * (`user_id`,`id`) ne couvre pas l'action, et un filtre sur elle lirait tout
 * le journal du compte pour en trouver `limit` dépôts. Ainsi une page lit
 * `limit` lignes au plus.
 * @param after_id avance jusqu'à la dernière ligne lue
 * @param read reçoit le nombre de lignes lues ; moins que `limit` : le journal est fini
 */
static bool armory_look_read_deposits( uint32 user_id, uint64& after_id, uint32 limit, uint32& read, std::set<t_itemid>& items ){
	read = 0;

	const std::string query = "SELECT `id`,`action`,`nameid` FROM `armory_log` WHERE `user_id`='" + std::to_string( user_id ) +
		"' AND `id`>'" + std::to_string( after_id ) + "' ORDER BY `id` ASC LIMIT " + std::to_string( limit );

	if( Sql_QueryStr( mmysql_handle, query.c_str() ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return false;
	}

	bool complete = true;
	int32 fetched;

	while( ( fetched = Sql_NextRow( mmysql_handle ) ) == SQL_SUCCESS ){
		char* id_data = nullptr;
		char* action_data = nullptr;
		char* nameid_data = nullptr;

		if( Sql_GetData( mmysql_handle, 0, &id_data, nullptr ) != SQL_SUCCESS || id_data == nullptr ||
			Sql_GetData( mmysql_handle, 1, &action_data, nullptr ) != SQL_SUCCESS || action_data == nullptr ||
			Sql_GetData( mmysql_handle, 2, &nameid_data, nullptr ) != SQL_SUCCESS || nameid_data == nullptr ){
			complete = false;
			break;
		}

		after_id = static_cast<uint64>( strtoull( id_data, nullptr, 10 ) );
		read++;

		const t_itemid nameid = static_cast<t_itemid>( strtoul( nameid_data, nullptr, 10 ) );
		uint32 rank;

		if( strtoul( action_data, nullptr, 10 ) == ARMORY_LOG_DEPOSIT && armory_look_rank( nameid, rank ) ){
			items.insert( nameid );
		}
	}

	if( fetched == SQL_ERROR ){
		Sql_ShowDebug( mmysql_handle );
		complete = false;
	}

	Sql_FreeResult( mmysql_handle );

	return complete;
}

/// Relit la collection d'une session, et lui apprend les looks que la base
/// tient et qu'elle ne savait pas : ils attendent dans `armory_look_news`.
/// @param send les envoie aussitôt à un client qui a demandé la collection ;
///   sinon ils partent avec le prochain verdict de l'armurerie
/// @return vrai si la session a appris un look : son compteur a grandi
static bool armory_look_refresh( map_session_data* sd, bool send ){
	if( !armory_look_enabled() ){
		return false;
	}

	std::vector<bool> before;
	std::vector<bool> after;

	armory_look_acquired( sd, before );

	if( !armory_look_load( sd ) ){
		return false;
	}

	armory_look_acquired( sd, after );

	const std::vector<s_armory_look>& catalog = armory_look_catalog();
	bool opened = false;

	for( size_t rank = 0; rank < catalog.size(); rank++ ){
		if( after[rank] && !before[rank] ){
			sd->armory_look_news.push_back( catalog[rank].nameid );
			opened = true;
		}
	}

	// Un personnage qui se charge encore n'a peut-être pas reçu ses succès : ils
	// se comptent quand il est chargé (armory_look_loaded).
	if( opened ){
		if( sd->state.pc_loaded ){
			achievement_update_objective( sd, AG_ARMORY_LOOK, 0 );
		}else{
			sd->state.armory_look_achievement_due = 1;
		}
	}

	if( send ){
		clif_moonclient_armory_look_news( *sd );
	}

	return opened;
}

void armory_look_loaded( map_session_data* sd ){
	if( sd == nullptr || !sd->state.armory_look_achievement_due ){
		return;
	}

	sd->state.armory_look_achievement_due = 0;
	achievement_update_objective( sd, AG_ARMORY_LOOK, 0 );
}

/// Les sessions en ligne de ces comptes Moonlight relisent leur collection.
/// @param except une session qui la sait déjà à jour
static void armory_look_refresh_users( const std::unordered_set<uint32>& user_ids, const map_session_data* except ){
	if( user_ids.empty() ){
		return;
	}

	struct s_mapiterator* iter = mapit_getallusers();

	for( map_session_data* pl_sd = static_cast<map_session_data*>( mapit_first( iter ) ); mapit_exists( iter ); pl_sd = static_cast<map_session_data*>( mapit_next( iter ) ) ){
		if( pl_sd != except && user_ids.count( pl_sd->status.user_id ) != 0 ){
			armory_look_refresh( pl_sd, true );
		}
	}

	mapit_free( iter );
}

/// Le staff dit qu'une pièce EST à l'armurerie : son look s'ouvre au compte,
/// sans auteur, comme par le rattrapage.
static void armory_look_open_settled( uint32 user_id, t_itemid nameid ){
	uint32 rank;

	if( !armory_look_enabled() || !armory_look_rank( nameid, rank ) ){
		return;
	}

	if( armory_exec( "INSERT IGNORE INTO `armory_look` (`user_id`,`nameid`,`account_id`,`char_id`) VALUES ('" +
			std::to_string( user_id ) + "','" + std::to_string( nameid ) + "','0','0')" ) > 0 ){
		armory_look_refresh_users( { user_id } );
	}
}

/// Ce qu'un pas du rattrapage fait au plus, et l'écart entre deux pas : le
/// map-server sert tout le monde entre deux. Un pas s'arrête au premier
/// plafond atteint, des comptes servis ou des lignes du journal lues : un
/// journal plus long que le second s'étale sur plusieurs pas.
static constexpr size_t ARMORY_LOOK_CATCHUP_USERS = 20;
static constexpr uint32 ARMORY_LOOK_CATCHUP_LOG_ROWS = 5000;
static constexpr t_tick ARMORY_LOOK_CATCHUP_INTERVAL_MS = 50;

/// Le rattrapage en cours, s'il y en a un.
static struct {
	bool running = false;
	uint32 staff_account = 0;
	uint32 staff_char = 0;
	std::vector<uint32> users;  ///< les comptes Moonlight qui ont une armurerie
	size_t next = 0;            ///< le compte en cours de lecture
	bool pieces_read = false;   ///< ses pièces rangées sont lues
	uint64 log_after = 0;       ///< la dernière ligne de son journal lue
	std::set<t_itemid> stored;  ///< ce qu'il a rangé un jour, lu jusque-là
	uint32 served = 0;
	uint32 looks = 0;
	uint32 rows = 0;
	bool failed = false;
} armory_look_catchup;

/// Ouvre à un compte Moonlight les looks de ce qu'il a rangé un jour et qui
/// n'ont pas encore leur ligne : une écriture s'il en manque, et une ligne au
/// journal s'il en a gagné.
/// @param served reçoit le compte s'il a gagné des lignes
static bool armory_look_catchup_user( map_session_data* staff, uint32 user_id, const std::set<t_itemid>& stored, std::unordered_set<uint32>& served ){
	std::set<t_itemid> had;

	if( !armory_look_read_items( "SELECT `nameid` FROM `armory_look` WHERE `user_id`='" + std::to_string( user_id ) + "'", had ) ){
		return false;
	}

	std::unordered_set<uint32> held;
	std::unordered_set<uint32> opened;
	std::string values;
	uint32 rank;

	for( const t_itemid nameid : had ){
		if( armory_look_rank( nameid, rank ) ){
			held.insert( rank );
		}
	}

	for( const t_itemid nameid : stored ){
		if( had.count( nameid ) != 0 ){
			continue;
		}

		if( !values.empty() ){
			values += ',';
		}

		values += "('" + std::to_string( user_id ) + "','" + std::to_string( nameid ) + "','0','0')";

		if( armory_look_rank( nameid, rank ) && held.count( rank ) == 0 ){
			opened.insert( rank );
		}
	}

	if( values.empty() ){
		return true;
	}

	const int64 written = armory_exec( "INSERT IGNORE INTO `armory_look` (`user_id`,`nameid`,`account_id`,`char_id`) VALUES " + values );

	if( written < 0 ){
		return false;
	}

	if( written == 0 ){
		return true;
	}

	s_armory_staff_target target = {};

	target.user_id = user_id;
	armory_log_staff( staff, ARMORY_LOG_STAFF_LOOKS, target, static_cast<uint32>( opened.size() ), static_cast<uint32>( written ) );

	served.insert( user_id );
	armory_look_catchup.served++;
	armory_look_catchup.looks += static_cast<uint32>( opened.size() );
	armory_look_catchup.rows += static_cast<uint32>( written );

	return true;
}

/// Sert les comptes suivants. Chacun est lu en entier — ses pièces rangées,
/// puis son journal page après page — avant qu'on écrive ce qui lui manque ;
/// celui dont le journal dépasse ce pas reprend au suivant, à sa page.
static void armory_look_catchup_step( map_session_data* staff ){
	auto& run = armory_look_catchup;
	c_armory_log_scope scope;
	std::unordered_set<uint32> served;
	size_t users = 0;
	uint32 log_rows = 0;

	while( run.next < run.users.size() && users < ARMORY_LOOK_CATCHUP_USERS && log_rows < ARMORY_LOOK_CATCHUP_LOG_ROWS ){
		const uint32 user_id = run.users[run.next];
		bool complete = true;

		if( !run.pieces_read ){
			// Ce que son armurerie range : armory_max_pieces plus
			// armory_max_costumes lignes au plus.
			complete = armory_look_read_items( "SELECT DISTINCT `nameid` FROM `armory_piece` WHERE `user_id`='" + std::to_string( user_id ) +
				"' AND `state` IN ('" + std::to_string( ARMORY_PIECE_STORED ) + "','" + std::to_string( ARMORY_PIECE_ENTERING ) + "','" +
				std::to_string( ARMORY_PIECE_HELD_ENTERING ) + "')", run.stored );
			run.pieces_read = true;
		}

		if( complete ){
			// Ce qui en est reparti : les dépôts de son journal.
			const uint32 limit = ARMORY_LOOK_CATCHUP_LOG_ROWS - log_rows;
			uint32 read = 0;

			complete = armory_look_read_deposits( user_id, run.log_after, limit, read, run.stored );
			log_rows += read;

			// Une page pleine : le journal peut continuer, au pas suivant.
			if( complete && read == limit ){
				continue;
			}
		}

		if( !complete || !armory_look_catchup_user( staff, user_id, run.stored, served ) ){
			run.failed = true;
		}

		run.next++;
		run.pieces_read = false;
		run.log_after = 0;
		run.stored.clear();
		users++;
	}

	armory_look_refresh_users( served );
}

/// Un pas du rattrapage. Il s'arrête si le membre du staff qui l'a lancé n'est
/// plus là : ses lignes de journal n'auraient plus d'auteur. Le relancer
/// reprend où il faut, ce qui est ouvert ne bouge pas.
static TIMER_FUNC( armory_look_catchup_timer ){
	auto& run = armory_look_catchup;

	if( !run.running ){
		return 0;
	}

	map_session_data* staff = map_id2sd( run.staff_account );

	if( staff == nullptr || staff->status.char_id != run.staff_char || !armory_look_enabled() ){
		ShowWarning( "armory_staff_looks: stopped at %u of %u user(s): the staff member who started it left (account %u, char %u). Run it again.\n",
			static_cast<uint32>( run.next ), static_cast<uint32>( run.users.size() ), run.staff_account, run.staff_char );
		run.running = false;
		return 0;
	}

	armory_look_catchup_step( staff );

	if( run.next < run.users.size() ){
		add_timer( gettick() + ARMORY_LOOK_CATCHUP_INTERVAL_MS, armory_look_catchup_timer, 0, 0 );
		return 0;
	}

	run.running = false;

	char message[CHAT_SIZE_MAX];

	safesnprintf( message, sizeof( message ), "armoryadmin looks : %s, %u entree(s) de l'album ouverte(s) a %u compte(s) Moonlight, %u ligne(s) ajoutee(s)",
		armory_result_name( run.failed ? ARMORY_FAIL : ARMORY_OK ), run.looks, run.served, run.rows );
	clif_displaymessage( staff->fd, message );
	ShowInfo( "armory_staff_looks: %u look(s) opened to %u user(s) of %u, %u row(s) added, by account %u, char %u%s.\n",
		run.looks, run.served, static_cast<uint32>( run.users.size() ), run.rows, run.staff_account, run.staff_char, run.failed ? " (some writes FAILED)" : "" );

	return 0;
}

e_armory_result armory_staff_looks( map_session_data* staff, uint32& users ){
	nullpo_retr( ARMORY_FAIL, staff );

	users = 0;

	if( !armory_look_enabled() ){
		return ARMORY_UNAVAILABLE;
	}

	if( armory_look_catchup.running ){
		return ARMORY_BUSY;
	}

	// Tout compte Moonlight qui a rangé une pièce un jour a sa ligne ici.
	if( Sql_QueryStr( mmysql_handle, "SELECT `user_id` FROM `armory_account` ORDER BY `user_id` ASC" ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return ARMORY_FAIL;
	}

	armory_look_catchup = {};

	char* data = nullptr;

	while( Sql_NextRow( mmysql_handle ) == SQL_SUCCESS ){
		if( Sql_GetData( mmysql_handle, 0, &data, nullptr ) == SQL_SUCCESS && data != nullptr ){
			const uint32 user_id = static_cast<uint32>( strtoul( data, nullptr, 10 ) );

			if( user_id != 0 ){
				armory_look_catchup.users.push_back( user_id );
			}
		}
	}

	Sql_FreeResult( mmysql_handle );

	users = static_cast<uint32>( armory_look_catchup.users.size() );
	armory_look_catchup.running = true;
	armory_look_catchup.staff_account = staff->status.account_id;
	armory_look_catchup.staff_char = staff->status.char_id;
	add_timer( gettick() + ARMORY_LOOK_CATCHUP_INTERVAL_MS, armory_look_catchup_timer, 0, 0 );

	return ARMORY_OK;
}
