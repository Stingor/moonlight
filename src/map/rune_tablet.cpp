// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

// [Stingor] Les tablettes de runes : voir rune_tablet.hpp.

#include "rune_tablet.hpp"

#include <algorithm>
#include <cstdlib> // strtoul

#include <common/nullpo.hpp>
#include <common/random.hpp>
#include <common/showmsg.hpp>
#include <common/sql.hpp>
#include <common/utilities.hpp>

#include "card_album.hpp"
#include "chrif.hpp" // chrif_save : l'inventaire suit la progression en base
#include "clif.hpp"
#include "itemdb.hpp"
#include "log.hpp"
#include "map.hpp" // mmysql_handle, mapit_*
#include "pc.hpp"
#include "script.hpp"
#include "status.hpp"

RuneDatabase rune_db;
RuneSetDatabase rune_set_db;
RuneDecomposeDatabase rune_decompose_db;

/// La variable permanente du personnage qui garde sa tablette active.
static const char* const RUNE_ACTIVE_REG = "RUNE_TABLET_SET";

/// L'objet qui nomme, dans item_reform.yml, la gravure des pièces. Personne ne le tient.
static const char* const RUNE_ENGRAVE_ITEM = "R_Ep17_Box";

/// Les deux tables sont là : relevé au démarrage.
static bool rune_tablet_ready = false;

/* ------------------------------------------------------------------------- *
 * Les bases
 * ------------------------------------------------------------------------- */

/// Lit une liste `- Item: / Amount:`. Un objet inconnu refuse l'entrée entière :
/// un coût amputé d'une ligne serait une remise, pas une donnée valable.
template <typename datatype>
bool RuneYamlDatabase<datatype>::parseCost( const ryml::NodeRef& list, std::vector<s_rune_cost>& out ){
	out.clear();

	for( const ryml::NodeRef& node : list ){
		std::string name;
		uint32 amount;

		if( !this->asString( node, "Item", name ) || !this->asUInt32( node, "Amount", amount ) ){
			return false;
		}

		std::shared_ptr<item_data> id = item_db.search_aegisname( name.c_str() );

		if( id == nullptr || amount == 0 || amount > static_cast<uint32>( MAX_AMOUNT ) ){
			this->invalidWarning( node, "Invalid cost: item \"%s\", amount %u.\n", name.c_str(), amount );
			return false;
		}

		out.push_back( { id->nameid, amount } );
	}

	return true;
}

const std::string RuneDatabase::getDefaultLocation(){
	return std::string( db_path ) + "/import/rune_db.yml";
}

uint64 RuneDatabase::parseBodyNode( const ryml::NodeRef& node ){
	auto rune = std::make_shared<s_rune_db>();

	if( !this->nodesExist( node, { "Id", "Name", "Cost" } ) || !this->asUInt32( node, "Id", rune->id ) ||
		!this->asString( node, "Name", rune->name ) || !this->parseCost( node["Cost"], rune->cost ) ){
		return 0;
	}

	this->put( rune->id, rune );

	return 1;
}

s_rune_set_bonus::~s_rune_set_bonus(){
	for( script_code* code : this->scripts ){
		script_free_code( code );
	}
}

/// Remplace chaque {} du gabarit par la valeur.
static std::string rune_fill( std::string text, int32 value ){
	const std::string number = std::to_string( value );

	for( size_t at = text.find( "{}" ); at != std::string::npos; at = text.find( "{}", at + number.size() ) ){
		text.replace( at, 2, number );
	}

	return text;
}

std::string s_rune_set_bonus::describe( uint8 level ) const {
	return rune_fill( this->text, this->values[std::min<size_t>( level, this->values.size() - 1 )] );
}

const std::string RuneSetDatabase::getDefaultLocation(){
	return std::string( db_path ) + "/import/rune_set_db.yml";
}

uint64 RuneSetDatabase::parseBodyNode( const ryml::NodeRef& node ){
	auto set = std::make_shared<s_rune_set_db>();

	if( !this->nodesExist( node, { "Id", "Name", "Episode", "Runes", "Cost", "Levels", "Bonuses", "Rewards" } ) ||
		!this->asUInt32( node, "Id", set->id ) || !this->asString( node, "Name", set->name ) ||
		!this->asUInt16( node, "Episode", set->episode ) || !this->parseCost( node["Cost"], set->cost ) ){
		return 0;
	}

	for( const ryml::NodeRef& runeNode : node["Runes"] ){
		uint32 rune_id;

		if( !this->asUInt32( runeNode, "Id", rune_id ) ){
			return 0;
		}

		if( !rune_db.exists( rune_id ) ){
			this->invalidWarning( runeNode, "Unknown rune %u.\n", rune_id );
			return 0;
		}

		set->runes.push_back( rune_id );
	}

	for( const ryml::NodeRef& levelNode : node["Levels"] ){
		uint16 level;
		s_rune_set_level info;

		if( !this->asUInt16( levelNode, "Level", level ) || !this->asUInt32Rate( levelNode, "Rate", info.rate, RUNE_RATE_BASE ) ||
			!this->asUInt32Rate( levelNode, "RateGain", info.rate_gain, RUNE_RATE_BASE ) ||
			!this->nodesExist( levelNode, { "Cost" } ) || !this->parseCost( levelNode["Cost"], info.cost ) ){
			return 0;
		}

		if( level == 0 || level > RUNE_SET_MAX_LEVEL ){
			this->invalidWarning( levelNode, "Level %hu is out of range 1..%u.\n", level, RUNE_SET_MAX_LEVEL );
			return 0;
		}

		set->levels[static_cast<uint8>( level )] = info;
	}

	for( const ryml::NodeRef& bonusNode : node["Bonuses"] ){
		auto bonus = std::make_shared<s_rune_set_bonus>();
		uint16 runes;
		std::string script;

		if( !this->asUInt16( bonusNode, "Runes", runes ) || !this->asString( bonusNode, "Text", bonus->text ) ||
			!this->asString( bonusNode, "Script", script ) || !this->nodesExist( bonusNode, { "Values" } ) ){
			return 0;
		}

		for( const ryml::NodeRef& valueNode : bonusNode["Values"] ){
			int32 value = 0;

			valueNode >> value;
			bonus->values.push_back( value );
		}

		if( runes == 0 || runes > set->runes.size() || bonus->values.size() != RUNE_SET_MAX_LEVEL + 1 ){
			this->invalidWarning( bonusNode, "Bonus at %hu runes with %zu values: expected 1..%zu runes and %u values.\n",
				runes, bonus->values.size(), set->runes.size(), RUNE_SET_MAX_LEVEL + 1 );
			return 0;
		}

		bonus->runes = static_cast<uint8>( runes );

		for( int32 value : bonus->values ){
			bonus->scripts.push_back( parse_script( rune_fill( script, value ).c_str(), this->getCurrentFile().c_str(),
				this->getLineNumber( bonusNode["Script"] ), SCRIPT_IGNORE_EXTERNAL_BRACKETS ) );
		}

		set->bonuses.push_back( bonus );
	}

	for( const ryml::NodeRef& rewardNode : node["Rewards"] ){
		uint16 slot;
		std::string name;

		if( !this->asUInt16( rewardNode, "Slot", slot ) || !this->asString( rewardNode, "Item", name ) ){
			return 0;
		}

		std::shared_ptr<item_data> id = item_db.search_aegisname( name.c_str() );

		if( id == nullptr || slot >= RUNE_REWARD_SLOTS ){
			this->invalidWarning( rewardNode, "Invalid reward: slot %hu, item \"%s\".\n", slot, name.c_str() );
			return 0;
		}

		set->rewards[static_cast<uint8>( slot )] = id->nameid;
	}

	this->put( set->id, set );

	return 1;
}

const std::string RuneDecomposeDatabase::getDefaultLocation(){
	return std::string( db_path ) + "/import/rune_decompose_db.yml";
}

void RuneDecomposeDatabase::clear(){
	TypesafeYamlDatabase::clear();
	this->recipe_of.clear();
}

uint64 RuneDecomposeDatabase::parseBodyNode( const ryml::NodeRef& node ){
	auto recipe = std::make_shared<s_rune_decompose>();

	if( !this->nodesExist( node, { "Id", "Single", "Bulk", "Cards" } ) || !this->asUInt32( node, "Id", recipe->id ) ){
		return 0;
	}

	auto parse_yields = [&]( const ryml::NodeRef& list, std::vector<s_rune_yield>& out ) -> bool {
		for( const ryml::NodeRef& yieldNode : list ){
			std::string name;
			s_rune_yield yield = {};

			if( !this->asString( yieldNode, "Item", name ) || !this->asUInt32( yieldNode, "Min", yield.min ) ||
				!this->asUInt32( yieldNode, "Max", yield.max ) || !this->asUInt32Rate( yieldNode, "Rate", yield.rate, RUNE_RATE_BASE ) ){
				return false;
			}

			std::shared_ptr<item_data> id = item_db.search_aegisname( name.c_str() );

			if( id == nullptr || yield.min == 0 || yield.max < yield.min ){
				this->invalidWarning( yieldNode, "Invalid yield: item \"%s\", %u to %u.\n", name.c_str(), yield.min, yield.max );
				return false;
			}

			yield.nameid = id->nameid;
			out.push_back( yield );
		}

		return true;
	};

	if( !parse_yields( node["Single"], recipe->single ) || !parse_yields( node["Bulk"], recipe->bulk ) ){
		return 0;
	}

	for( const ryml::NodeRef& cardNode : node["Cards"] ){
		std::string name;

		c4::from_chars( cardNode.key(), &name );

		std::shared_ptr<item_data> id = item_db.search_aegisname( name.c_str() );

		if( id == nullptr || !card_album_is_collectible( id->nameid ) ){
			this->invalidWarning( cardNode, "\"%s\" is not a card, skipping.\n", name.c_str() );
			continue;
		}

		this->recipe_of[id->nameid] = recipe->id;
	}

	this->put( recipe->id, recipe );

	return 1;
}

std::shared_ptr<s_rune_decompose> RuneDecomposeDatabase::of_item( t_itemid nameid ){
	auto it = this->recipe_of.find( nameid );

	return it != this->recipe_of.end() ? this->find( it->second ) : nullptr;
}

/* ------------------------------------------------------------------------- *
 * L'état du compte
 * ------------------------------------------------------------------------- */

/// La colonne `index` de la ligne courante, en nombre. 0 si elle est absente.
static uint32 rune_sql_uint( size_t index ){
	char* data = nullptr;

	if( Sql_GetData( mmysql_handle, index, &data, nullptr ) != SQL_SUCCESS || data == nullptr ){
		return 0;
	}

	return static_cast<uint32>( strtoul( data, nullptr, 10 ) );
}

/**
 * Relit les lignes du compte dans sd.rune_tablet. En échec, l'ancien état reste :
 * une coupure de la base ne doit pas éteindre les bonus d'un joueur.
 */
static bool rune_tablet_read( map_session_data& sd ){
	if( sd.status.user_id == 0 ){
		return false;
	}

	std::set<uint32> runes;
	std::map<uint32, s_rune_set_progress> sets;

	if( Sql_Query( mmysql_handle, "SELECT `rune_id` FROM `rune_tablet_rune` WHERE `user_id` = '%u'", sd.status.user_id ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return false;
	}

	while( Sql_NextRow( mmysql_handle ) == SQL_SUCCESS ){
		runes.insert( rune_sql_uint( 0 ) );
	}

	Sql_FreeResult( mmysql_handle );

	if( Sql_Query( mmysql_handle, "SELECT `set_id`, `level`, `pity`, `rewards` FROM `rune_tablet_set` WHERE `user_id` = '%u'",
			sd.status.user_id ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return false;
	}

	while( Sql_NextRow( mmysql_handle ) == SQL_SUCCESS ){
		s_rune_set_progress& progress = sets[rune_sql_uint( 0 )];

		progress.level = static_cast<uint8>( std::min<uint32>( rune_sql_uint( 1 ), RUNE_SET_MAX_LEVEL ) );
		progress.pity = std::min( rune_sql_uint( 2 ), RUNE_RATE_BASE );
		progress.rewards = rune_sql_uint( 3 );
	}

	Sql_FreeResult( mmysql_handle );

	sd.rune_tablet.runes = std::move( runes );
	sd.rune_tablet.sets = std::move( sets );

	return true;
}

void rune_tablet_load( map_session_data* sd ){
	nullpo_retv( sd );

	rune_tablet_read( *sd );
	sd->rune_tablet.active = static_cast<uint32>( pc_readglobalreg( sd, add_str( RUNE_ACTIVE_REG ) ) );
}

/// Une opération a réussi : le sac part en base, et chaque session du compte
/// relit la progression puis recalcule ses statistiques.
static void rune_tablet_changed( map_session_data& sd ){
	chrif_save( &sd, CSAVE_INVENTORY );

	s_mapiterator* iter = mapit_getallusers();

	for( map_session_data* other = reinterpret_cast<map_session_data*>( mapit_first( iter ) ); mapit_exists( iter );
		other = reinterpret_cast<map_session_data*>( mapit_next( iter ) ) ){
		if( other->status.user_id != sd.status.user_id || !other->state.active ){
			continue;
		}

		rune_tablet_read( *other );

		if( other->rune_tablet.active != 0 ){
			status_calc_pc( other, SCO_NONE );
		}
	}

	mapit_free( iter );
}

size_t rune_set_active_runes( const map_session_data& sd, const s_rune_set_db& set ){
	return std::count_if( set.runes.begin(), set.runes.end(),
		[&]( uint32 rune_id ){ return sd.rune_tablet.runes.count( rune_id ) > 0; } );
}

static const s_rune_set_progress* rune_set_progress( const map_session_data& sd, uint32 set_id ){
	auto it = sd.rune_tablet.sets.find( set_id );

	return it != sd.rune_tablet.sets.end() ? &it->second : nullptr;
}

uint32 rune_set_chance( const map_session_data& sd, const s_rune_set_db& set ){
	const s_rune_set_progress* progress = rune_set_progress( sd, set.id );

	if( progress == nullptr ){
		return 0;
	}

	auto next = set.levels.find( progress->level + 1 );

	return next != set.levels.end() ? std::min( next->second.rate + progress->pity, RUNE_RATE_BASE ) : 0;
}

/// La case `slot` est-elle gagnée ? Suppose l'ensemble activé.
static bool rune_reward_earned( const map_session_data& sd, const s_rune_set_db& set, uint8 slot ){
	const size_t active = rune_set_active_runes( sd, set );

	if( slot == 0 ){
		return true;
	}

	return slot == RUNE_REWARD_SLOTS - 1 ? active == set.runes.size() : active >= static_cast<size_t>( slot ) + 1;
}

/* ------------------------------------------------------------------------- *
 * Les objets
 * ------------------------------------------------------------------------- */

/// Une ligne du sac qui peut payer un coût : ni louée, ni équipée.
static bool rune_item_payable( const struct item& it, t_itemid nameid ){
	return it.nameid == nameid && it.amount > 0 && it.expire_time == 0 && it.equip == 0;
}

static bool rune_can_pay( const map_session_data& sd, const std::vector<s_rune_cost>& cost ){
	for( const s_rune_cost& line : cost ){
		uint64 owned = 0;

		for( const struct item& it : sd.inventory.u.items_inventory ){
			if( rune_item_payable( it, line.nameid ) ){
				owned += it.amount;
			}
		}

		if( owned < line.amount ){
			return false;
		}
	}

	return true;
}

/// À n'appeler qu'après rune_can_pay, sans rien entre les deux qui touche au sac.
static void rune_pay( map_session_data& sd, const std::vector<s_rune_cost>& cost ){
	for( const s_rune_cost& line : cost ){
		int32 left = static_cast<int32>( line.amount );

		for( int16 i = 0; i < MAX_INVENTORY && left > 0; i++ ){
			const struct item& it = sd.inventory.u.items_inventory[i];

			if( rune_item_payable( it, line.nameid ) ){
				const int32 taken = std::min<int32>( left, it.amount );

				pc_delitem( &sd, i, taken, 0, 0, LOG_TYPE_SCRIPT );
				left -= taken;
			}
		}
	}
}

static e_additem_result rune_give( map_session_data& sd, t_itemid nameid, uint32 amount ){
	struct item it = {};

	it.nameid = nameid;
	it.identify = 1;

	const e_additem_result result = pc_additem( &sd, &it, static_cast<int32>( amount ), LOG_TYPE_SCRIPT );

	if( result != ADDITEM_SUCCESS ){
		clif_additem( &sd, 0, 0, result );
	}

	return result;
}

/// Ce qui interdit tout mouvement d'objets.
static e_rune_result rune_check( const map_session_data& sd ){
	if( sd.status.user_id == 0 ){
		return RUNE_NO_ACCOUNT;
	}

	if( sd.state.trading || sd.state.vending || sd.state.buyingstore || sd.state.autotrade || sd.state.banking ||
		sd.state.callshop || sd.state.storage_flag != 0 ){
		return RUNE_BUSY;
	}

	return RUNE_OK;
}

/// Exécute une écriture conditionnelle. Vrai si une ligne a bougé.
#define rune_sql_moved( ... ) rune_sql_result( Sql_Query( mmysql_handle, __VA_ARGS__ ) )

static bool rune_sql_result( int32 status ){
	if( status != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return false;
	}

	return Sql_NumRowsAffected( mmysql_handle ) > 0;
}

/* ------------------------------------------------------------------------- *
 * Les opérations
 * ------------------------------------------------------------------------- */

e_rune_result rune_activate( map_session_data& sd, uint32 rune_id ){
	std::shared_ptr<s_rune_db> rune = rune_db.find( rune_id );
	const e_rune_result check = rune_check( sd );

	if( check != RUNE_OK ){
		return check;
	}

	if( rune == nullptr || !rune_tablet_read( sd ) ){
		return RUNE_FAIL;
	}

	if( sd.rune_tablet.runes.count( rune_id ) > 0 ){
		return RUNE_ALREADY;
	}

	if( !rune_can_pay( sd, rune->cost ) ){
		return RUNE_NO_MATERIAL;
	}

	if( !rune_sql_moved( "INSERT IGNORE INTO `rune_tablet_rune` (`user_id`, `rune_id`) VALUES ('%u', '%u')", sd.status.user_id, rune_id ) ){
		return RUNE_FAIL;
	}

	rune_pay( sd, rune->cost );
	rune_tablet_changed( sd );

	return RUNE_OK;
}

e_rune_result rune_set_activate( map_session_data& sd, uint32 set_id ){
	std::shared_ptr<s_rune_set_db> set = rune_set_db.find( set_id );
	const e_rune_result check = rune_check( sd );

	if( check != RUNE_OK ){
		return check;
	}

	if( set == nullptr || !rune_tablet_read( sd ) ){
		return RUNE_FAIL;
	}

	if( rune_set_progress( sd, set_id ) != nullptr ){
		return RUNE_ALREADY;
	}

	if( rune_set_active_runes( sd, *set ) < RUNE_SET_MIN_RUNES ){
		return RUNE_LOCKED;
	}

	if( !rune_can_pay( sd, set->cost ) ){
		return RUNE_NO_MATERIAL;
	}

	if( !rune_sql_moved( "INSERT IGNORE INTO `rune_tablet_set` (`user_id`, `set_id`) VALUES ('%u', '%u')", sd.status.user_id, set_id ) ){
		return RUNE_FAIL;
	}

	rune_pay( sd, set->cost );
	rune_tablet_changed( sd );

	return RUNE_OK;
}

e_rune_result rune_set_refine( map_session_data& sd, uint32 set_id ){
	std::shared_ptr<s_rune_set_db> set = rune_set_db.find( set_id );
	const e_rune_result check = rune_check( sd );

	if( check != RUNE_OK ){
		return check;
	}

	if( set == nullptr || !rune_tablet_read( sd ) ){
		return RUNE_FAIL;
	}

	const s_rune_set_progress* progress = rune_set_progress( sd, set_id );

	if( progress == nullptr ){
		return RUNE_LOCKED;
	}

	const uint32 level = progress->level;
	auto next = set->levels.find( static_cast<uint8>( level + 1 ) );

	if( next == set->levels.end() ){
		return RUNE_MAX_LEVEL;
	}

	if( !rune_can_pay( sd, next->second.cost ) ){
		return RUNE_NO_MATERIAL;
	}

	const bool success = rnd_chance( rune_set_chance( sd, *set ), RUNE_RATE_BASE );
	bool moved;

	// Le niveau lu fait partie de la condition : si une autre session a raffiné
	// entre-temps, cet essai ne coûte rien et ne donne rien.
	if( success ){
		moved = rune_sql_moved( "UPDATE `rune_tablet_set` SET `level` = `level` + 1, `pity` = 0 WHERE `user_id` = '%u' AND `set_id` = '%u' AND `level` = '%u'",
			sd.status.user_id, set_id, level );
	}else{
		moved = rune_sql_moved( "UPDATE `rune_tablet_set` SET `pity` = `pity` + '%u' WHERE `user_id` = '%u' AND `set_id` = '%u' AND `level` = '%u'",
			next->second.rate_gain, sd.status.user_id, set_id, level );
	}

	if( !moved ){
		return RUNE_FAIL;
	}

	rune_pay( sd, next->second.cost );
	rune_tablet_changed( sd );

	return success ? RUNE_OK : RUNE_REFINE_FAILED;
}

e_rune_result rune_set_claim( map_session_data& sd, uint32 set_id, uint32 slot ){
	std::shared_ptr<s_rune_set_db> set = rune_set_db.find( set_id );
	const e_rune_result check = rune_check( sd );

	if( check != RUNE_OK ){
		return check;
	}

	if( set == nullptr || slot >= RUNE_REWARD_SLOTS || !rune_tablet_read( sd ) ){
		return RUNE_FAIL;
	}

	const s_rune_set_progress* progress = rune_set_progress( sd, set_id );
	const auto reward = set->rewards.find( static_cast<uint8>( slot ) );
	const uint32 bit = 1u << slot;

	if( progress == nullptr || reward == set->rewards.end() || !rune_reward_earned( sd, *set, reward->first ) ){
		return RUNE_LOCKED;
	}

	if( ( progress->rewards & bit ) != 0 ){
		return RUNE_ALREADY;
	}

	// La base d'abord : deux sessions ne prennent pas la même récompense.
	if( !rune_sql_moved( "UPDATE `rune_tablet_set` SET `rewards` = `rewards` | %u WHERE `user_id` = '%u' AND `set_id` = '%u' AND (`rewards` & %u) = 0",
			bit, sd.status.user_id, set_id, bit ) ){
		return RUNE_FAIL;
	}

	if( rune_give( sd, reward->second, 1 ) != ADDITEM_SUCCESS ){
		if( !rune_sql_moved( "UPDATE `rune_tablet_set` SET `rewards` = `rewards` & ~%u WHERE `user_id` = '%u' AND `set_id` = '%u'",
				bit, sd.status.user_id, set_id ) ){
			ShowError( "rune_set_claim: recompense %u de l'ensemble %u perdue pour le compte %u.\n", reward->second, set_id, sd.status.user_id );
		}
		rune_tablet_read( sd );
		return RUNE_NO_ROOM;
	}

	rune_tablet_changed( sd );

	return RUNE_OK;
}

e_rune_result rune_set_equip( map_session_data& sd, uint32 set_id ){
	if( sd.status.user_id == 0 ){
		return RUNE_NO_ACCOUNT;
	}

	if( set_id != 0 && ( !rune_set_db.exists( set_id ) || !rune_tablet_read( sd ) || rune_set_progress( sd, set_id ) == nullptr ) ){
		return RUNE_LOCKED;
	}

	pc_setglobalreg( &sd, add_str( RUNE_ACTIVE_REG ), set_id );
	sd.rune_tablet.active = set_id;
	status_calc_pc( &sd, SCO_NONE );

	return RUNE_OK;
}

/* ------------------------------------------------------------------------- *
 * La décomposition
 * ------------------------------------------------------------------------- */

/// Une carte du sac offerte à la décomposition : ni liée, ni louée, ni favorite.
static bool rune_card_free( const struct item& it ){
	return it.nameid != 0 && it.amount > 0 && it.bound == BOUND_NONE && it.expire_time == 0 && it.equip == 0 && it.favorite == 0;
}

std::vector<s_rune_card> rune_decompose_list( map_session_data& sd, bool album ){
	std::map<t_itemid, uint32> found;

	if( album ){
		card_album_load( &sd );

		for( const s_card_album_entry& entry : sd.card_album ){
			if( entry.amount > 0 && rune_decompose_db.of_item( entry.nameid ) != nullptr ){
				found[entry.nameid] = entry.amount;
			}
		}
	}else{
		for( const struct item& it : sd.inventory.u.items_inventory ){
			if( rune_card_free( it ) && rune_decompose_db.of_item( it.nameid ) != nullptr ){
				found[it.nameid] += it.amount;
			}
		}
	}

	std::vector<s_rune_card> list;

	for( const auto& [nameid, amount] : found ){
		list.push_back( { nameid, amount } );
	}

	return list;
}

/// Prend `amount` cartes du sac. Le compte a été vérifié juste avant.
static void rune_take_cards( map_session_data& sd, t_itemid nameid, uint32 amount ){
	int32 left = static_cast<int32>( amount );

	for( int16 i = 0; i < MAX_INVENTORY && left > 0; i++ ){
		const struct item& it = sd.inventory.u.items_inventory[i];

		if( it.nameid == nameid && rune_card_free( it ) ){
			const int32 taken = std::min<int32>( left, it.amount );

			pc_delitem( &sd, i, taken, 0, 0, LOG_TYPE_SCRIPT );
			left -= taken;
		}
	}
}

e_rune_result rune_decompose( map_session_data& sd, t_itemid nameid, uint32 amount, bool album, std::vector<s_rune_card>* gained ){
	std::shared_ptr<s_rune_decompose> recipe = rune_decompose_db.of_item( nameid );
	const e_rune_result check = rune_check( sd );

	if( check != RUNE_OK ){
		return check;
	}

	if( recipe == nullptr || amount == 0 || amount > static_cast<uint32>( MAX_AMOUNT ) ){
		return RUNE_FAIL;
	}

	const std::vector<s_rune_card> owned = rune_decompose_list( sd, album );

	if( std::none_of( owned.begin(), owned.end(), [&]( const s_rune_card& card ){ return card.nameid == nameid && card.amount >= amount; } ) ){
		return RUNE_NO_MATERIAL;
	}

	// Le tirage se fait AVANT de toucher aux cartes : la place est vérifiée sur ce
	// qui sera vraiment rendu.
	std::map<t_itemid, uint32> gains;

	auto roll = [&]( const std::vector<s_rune_yield>& yields, uint32 times ){
		for( uint32 i = 0; i < times; i++ ){
			for( const s_rune_yield& yield : yields ){
				if( rnd_chance( yield.rate, RUNE_RATE_BASE ) ){
					gains[yield.nameid] += rnd_value( yield.min, yield.max );
				}
			}
		}
	};

	roll( recipe->bulk, amount / RUNE_DECOMPOSE_BULK );
	roll( recipe->single, amount % RUNE_DECOMPOSE_BULK );

	s_inventory_room room;
	uint64 weight = 0;

	for( const auto& [gain_id, gain] : gains ){
		std::shared_ptr<item_data> id = item_db.find( gain_id );

		if( id == nullptr || gain > static_cast<uint32>( MAX_AMOUNT ) ){
			return RUNE_NO_ROOM;
		}

		switch( pc_checkadditem( &sd, gain_id, static_cast<int32>( gain ) ) ){
			case CHKADDITEM_OVERAMOUNT:
				return RUNE_NO_ROOM;
			case CHKADDITEM_NEW:
				room.add( id.get(), 1 );
				break;
			default:
				break;
		}

		weight += static_cast<uint64>( id->weight ) * gain;
	}

	if( !room.fits( &sd ) || sd.weight + weight > sd.max_weight ){
		return RUNE_NO_ROOM;
	}

	if( album ){
		// L'album se tient comme un coffre. S'il était déjà ouvert par cette
		// session, il le reste, et sa fenêtre reçoit la nouvelle réserve.
		const bool held_before = card_album_is_open( &sd );

		if( card_album_open( &sd ) != CARD_ALBUM_OK ){
			return RUNE_ALBUM_IN_USE;
		}

		const bool taken = card_album_take( &sd, nameid, amount );

		if( held_before ){
			clif_moonclient_card_album( sd, CARD_ALBUM_OK );
		}else{
			card_album_close( &sd );
		}

		if( !taken ){
			return RUNE_NO_MATERIAL;
		}
	}else{
		rune_take_cards( sd, nameid, amount );
	}

	for( const auto& [gain_id, gain] : gains ){
		if( rune_give( sd, gain_id, gain ) != ADDITEM_SUCCESS ){
			ShowError( "rune_decompose: %u x %u non rendus au compte %u, malgre la place verifiee.\n", gain, gain_id, sd.status.user_id );
		}else if( gained != nullptr ){
			gained->push_back( { gain_id, gain } );
		}
	}

	chrif_save( &sd, CSAVE_INVENTORY );

	return RUNE_OK;
}

/* ------------------------------------------------------------------------- *
 * La gravure
 * ------------------------------------------------------------------------- */

e_rune_result rune_engrave_open( map_session_data& sd ){
	const e_rune_result check = rune_check( sd );

	if( check != RUNE_OK ){
		return check;
	}

	std::shared_ptr<item_data> id = item_db.search_aegisname( RUNE_ENGRAVE_ITEM );

	if( id == nullptr || !item_reform_db.exists( id->nameid ) ){
		ShowError( "rune_engrave_open: %s n'est pas dans item_reform.yml.\n", RUNE_ENGRAVE_ITEM );
		return RUNE_FAIL;
	}

	// La suite est celle de toute réforme : ses matériaux et ses refus aussi.
	clif_item_reform_open( sd, id->nameid );

	return RUNE_OK;
}

/* ------------------------------------------------------------------------- *
 * Les statistiques
 * ------------------------------------------------------------------------- */

std::vector<script_code*> rune_tablet_scripts( const map_session_data& sd ){
	std::vector<script_code*> scripts;
	const s_rune_set_progress* progress = sd.rune_tablet.active != 0 ? rune_set_progress( sd, sd.rune_tablet.active ) : nullptr;

	if( progress == nullptr ){
		return scripts;
	}

	std::shared_ptr<s_rune_set_db> set = rune_set_db.find( sd.rune_tablet.active );

	if( set == nullptr ){
		return scripts;
	}

	const size_t active = rune_set_active_runes( sd, *set );

	for( const std::shared_ptr<s_rune_set_bonus>& bonus : set->bonuses ){
		if( active >= bonus->runes && bonus->scripts[progress->level] != nullptr ){
			scripts.push_back( bonus->scripts[progress->level] );
		}
	}

	return scripts;
}

/* ------------------------------------------------------------------------- *
 * La fenêtre (CZ 0x0F93 -> ZC 0x0F94)
 * ------------------------------------------------------------------------- */

/// Rend l'issue d'une commande et, si `complete`, l'état entier du compte.
static void clif_moonlight_rune_state( map_session_data& sd, e_rune_result result, const PACKET_CZ_MOONLIGHT_RUNE_CMD& asked, bool complete,
	const std::vector<s_rune_card>& gains ){
	const int32 fd = sd.fd;

	if( !session_isActive( fd ) ){
		return;
	}

	// nameid -> sac, album.
	std::map<t_itemid, std::pair<uint32, uint32>> cards;

	if( complete ){
		for( const s_rune_card& card : rune_decompose_list( sd, false ) ){
			cards[card.nameid].first = card.amount;
		}
		for( const s_rune_card& card : rune_decompose_list( sd, true ) ){
			cards[card.nameid].second = card.amount;
		}
	}

	const size_t rune_count = complete ? sd.rune_tablet.runes.size() : 0;
	const size_t set_count = complete ? sd.rune_tablet.sets.size() : 0;
	const size_t before_cards = sizeof( PACKET_ZC_MOONLIGHT_RUNE_STATE ) + rune_count * sizeof( MOONLIGHT_RUNE_STATE_RUNE ) +
		set_count * sizeof( MOONLIGHT_RUNE_STATE_SET ) + gains.size() * sizeof( MOONLIGHT_RUNE_STATE_GAIN );
	// `packetLength` est un int16. Un millier de cartes se décomposent, soit 12 Ko :
	// la borne ne sert qu'à ne jamais écrire une longueur fausse.
	const size_t most_cards = ( INT16_MAX - before_cards ) / sizeof( MOONLIGHT_RUNE_STATE_CARD );
	const size_t card_count = std::min( cards.size(), most_cards );
	const size_t length = before_cards + card_count * sizeof( MOONLIGHT_RUNE_STATE_CARD );

	WFIFOHEAD( fd, length );

	PACKET_ZC_MOONLIGHT_RUNE_STATE* p = reinterpret_cast<PACKET_ZC_MOONLIGHT_RUNE_STATE*>( WFIFOP( fd, 0 ) );

	p->packetType = HEADER_ZC_MOONLIGHT_RUNE_STATE;
	p->packetLength = static_cast<int16>( length );
	p->result = static_cast<uint8>( result );
	p->cmd = asked.cmd;
	p->complete = complete ? 1 : 0;
	p->arg = asked.arg;
	p->active = complete ? sd.rune_tablet.active : 0;
	p->rune_count = static_cast<uint16>( rune_count );
	p->set_count = static_cast<uint16>( set_count );
	p->card_count = static_cast<uint16>( card_count );
	p->gain_count = static_cast<uint16>( gains.size() );

	uint8* out = reinterpret_cast<uint8*>( p + 1 );
	auto put = [&out]( const auto& entry ){
		memcpy( out, &entry, sizeof( entry ) );
		out += sizeof( entry );
	};

	if( complete ){
		for( uint32 rune_id : sd.rune_tablet.runes ){
			put( MOONLIGHT_RUNE_STATE_RUNE{ rune_id } );
		}
		for( const auto& [set_id, progress] : sd.rune_tablet.sets ){
			put( MOONLIGHT_RUNE_STATE_SET{ set_id, progress.level, progress.pity, progress.rewards } );
		}
	}

	size_t left = card_count;

	for( auto it = cards.begin(); it != cards.end() && left > 0; ++it, --left ){
		put( MOONLIGHT_RUNE_STATE_CARD{ static_cast<uint32>( it->first ), it->second.first, it->second.second } );
	}
	for( const s_rune_card& gain : gains ){
		put( MOONLIGHT_RUNE_STATE_GAIN{ static_cast<uint32>( gain.nameid ), gain.amount } );
	}

	WFIFOSET( fd, length );
}

/// Une commande de la fenêtre. Un dialogue ouvert l'interdit : un script de PNJ a
/// pu compter les objets du sac avant de les prendre.
static e_rune_result rune_window_command( map_session_data& sd, const PACKET_CZ_MOONLIGHT_RUNE_CMD& asked, std::vector<s_rune_card>& gains ){
	if( asked.cmd == RUNE_CMD_REFRESH ){
		return sd.status.user_id == 0 ? RUNE_NO_ACCOUNT : ( rune_tablet_read( sd ) ? RUNE_OK : RUNE_FAIL );
	}

	if( pc_isdead( &sd ) || pc_cant_act( &sd ) ){
		return RUNE_BUSY;
	}

	switch( asked.cmd ){
		case RUNE_CMD_ACTIVATE:
			return rune_activate( sd, asked.arg );
		case RUNE_CMD_SET_ACTIVATE:
			return rune_set_activate( sd, asked.arg );
		case RUNE_CMD_REFINE:
			return rune_set_refine( sd, asked.arg );
		case RUNE_CMD_CLAIM:
			return rune_set_claim( sd, asked.arg, asked.amount );
		case RUNE_CMD_EQUIP:
			// La fenêtre ne remplace pas une tablette : elle la fait retirer d'abord.
			if( asked.arg != 0 && sd.rune_tablet.active != 0 ){
				return RUNE_ALREADY_EQUIPPED;
			}
			return rune_set_equip( sd, asked.arg );
		case RUNE_CMD_DECOMPOSE:
			return rune_decompose( sd, asked.arg, asked.amount, asked.album != 0, &gains );
		case RUNE_CMD_ENGRAVE:
			return rune_engrave_open( sd );
		default:
			return RUNE_FAIL;
	}
}

void clif_parse_moonlight_rune_cmd( int32 fd, map_session_data* sd ){
	nullpo_retv( sd );

	if( !rune_tablet_ready || !sd->state.client_verified || !sd->state.pc_loaded ||
		RFIFOW( fd, 2 ) < static_cast<int32>( sizeof( PACKET_CZ_MOONLIGHT_RUNE_CMD ) ) ){
		return;
	}

	// Une COPIE : une opération écrit au char-server et peut déplacer les tampons.
	const PACKET_CZ_MOONLIGHT_RUNE_CMD asked = *reinterpret_cast<const PACKET_CZ_MOONLIGHT_RUNE_CMD*>( RFIFOP( fd, 0 ) );
	std::vector<s_rune_card> gains;

	// Le client attend une réponse à chaque commande : celle-ci ne lit rien.
	if( !clif_moonlight_throttle_pass( *sd, MOONLIGHT_THROTTLE_RUNE_TABLET ) ){
		clif_moonlight_rune_state( *sd, RUNE_TOO_SOON, asked, false, gains );
		return;
	}

	const e_rune_result result = rune_window_command( *sd, asked, gains );

	// APRÈS l'opération, donc après les paquets d'inventaire qu'elle a émis.
	clif_moonlight_rune_state( *sd, result, asked, true, gains );
}

bool rune_tablet_enabled( void ){
	return rune_tablet_ready;
}

void do_init_rune_tablet( void ){
	rune_db.load();
	rune_set_db.load();
	rune_decompose_db.load();

	constexpr uint32 TABLES = 2;
	uint32 found = 0;

	if( Sql_Query( mmysql_handle, "SELECT COUNT(*) FROM `information_schema`.`tables` WHERE `table_schema` = DATABASE() AND `table_name` IN ('rune_tablet_rune', 'rune_tablet_set')" ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
	}else if( Sql_NextRow( mmysql_handle ) == SQL_SUCCESS ){
		found = rune_sql_uint( 0 );
	}

	Sql_FreeResult( mmysql_handle );
	rune_tablet_ready = found == TABLES;

	if( !rune_tablet_ready ){
		ShowWarning( "rune_tablet: tables absentes (sql-files/rune_tablet.sql), les tablettes de runes sont fermees.\n" );
	}
}

void do_final_rune_tablet( void ){
	rune_decompose_db.clear();
	rune_set_db.clear();
	rune_db.clear();
}
