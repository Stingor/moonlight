// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "armory.hpp"

#include <algorithm> // std::find, std::min
#include <cstdlib> // strtoul, strtoull
#include <cstring> // memcpy, strnlen
#include <unordered_map>
#include <unordered_set>

#include <common/nullpo.hpp>
#include <common/showmsg.hpp>
#include <common/sql.hpp>
#include <common/strlib.hpp> // StringBuf

#include "battle.hpp" // battle_config.armory_max_pieces
#include "chrif.hpp" // chrif_save : le sac suit l'armurerie en base
#include "itemdb.hpp"
#include "log.hpp"
#include "map.hpp" // mmysql_handle
#include "pc.hpp"
#include "script.hpp" // PCBLOCK_EQUIP
#include "status.hpp" // SC_PYROCLASTIC

// Le schéma nomme ses colonnes de cartes et d'options une à une.
static_assert( MAX_SLOTS == 4, "armory_piece porte card0 a card3" );
static_assert( MAX_ITEM_RDM_OPT == 5, "armory_piece porte option_*0 a option_*4" );

/* ------------------------------------------------------------------------- *
 * Le verrou : un porteur par compte Moonlight
 * ------------------------------------------------------------------------- */

/// user_id -> account_id de la session qui tient l'armurerie. Une session y
/// figure exactement tant que son bit `state.armory_open` est posé.
static std::unordered_map<uint32, uint32> armory_holders;

bool armory_is_open( const map_session_data* sd ){
	return sd != nullptr && sd->state.armory_open != 0;
}

/// Ce qui interdit de déplacer une pièce : un échange, une boutique de joueur
/// ou de PNJ, un troc, un PNJ, la banque, un storage ouvert, une interface qui
/// tient une case du sac (raffinage, enchantement, réforme), un statut qui fige
/// le personnage. Deux conteneurs pourraient ne pas s'accorder sur qui tient la
/// pièce, ou une interface garder la case d'une pièce partie.
static bool armory_is_busy( map_session_data* sd ){
	return pc_istrading2( sd ) || pc_cant_act2( sd );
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

e_armory_result armory_open( map_session_data* sd ){
	nullpo_retr( ARMORY_FAIL, sd );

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

/// Les conditions de tout geste qui écrit.
static e_armory_result armory_gate( map_session_data* sd ){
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
	"`stored_by_account`,`stored_by_char`,`holder_account`,`holder_char`";

/// Lit la ligne courante du résultat. Faux si une colonne manque.
/// @param with_holder_name une colonne de plus suit : le nom de qui la tient
static bool armory_read_row( s_armory_piece& piece, bool with_holder_name = false ){
	size_t column = 0;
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
	piece.state = next_u32() == ARMORY_PIECE_STORED ? ARMORY_PIECE_STORED : ARMORY_PIECE_OUT;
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
static e_armory_read armory_select_one( uint32 user_id, const char* condition_column, uint64 value, s_armory_piece& piece ){
	if( Sql_Query( mmysql_handle,
			"SELECT %s FROM `armory_piece` WHERE `user_id` = '%u' AND `%s` = '%" PRIu64 "'",
			ARMORY_ROW_COLUMNS, user_id, condition_column, value ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return ARMORY_READ_ERROR;
	}

	e_armory_read read;

	switch( Sql_NextRow( mmysql_handle ) ){
		case SQL_SUCCESS:
			read = armory_read_row( piece ) ? ARMORY_READ_FOUND : ARMORY_READ_ERROR;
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

/// Combien de lignes ce compte Moonlight a, et combien portent cet exemplaire.
static bool armory_count( uint32 user_id, uint64 unique_id, uint32& count, uint32& same_unique_id ){
	count = 0;
	same_unique_id = 0;

	if( Sql_Query( mmysql_handle,
			"SELECT COUNT(*), COALESCE(SUM(`unique_id` = '%" PRIu64 "'), 0) FROM `armory_piece` WHERE `user_id` = '%u'",
			unique_id, user_id ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return false;
	}

	bool read = false;

	if( Sql_NextRow( mmysql_handle ) == SQL_SUCCESS ){
		char* count_data = nullptr;
		char* same_data = nullptr;

		if( Sql_GetData( mmysql_handle, 0, &count_data, nullptr ) == SQL_SUCCESS && count_data != nullptr &&
			Sql_GetData( mmysql_handle, 1, &same_data, nullptr ) == SQL_SUCCESS && same_data != nullptr ){
			count = static_cast<uint32>( strtoul( count_data, nullptr, 10 ) );
			same_unique_id = static_cast<uint32>( strtoul( same_data, nullptr, 10 ) );
			read = true;
		}
	}

	Sql_FreeResult( mmysql_handle );

	return read;
}

/// Écrit dans `buf` l'insertion d'une ligne neuve. UNE requête, conditionnelle :
/// la ligne n'entre que sous le plafond, et la clé unique (user_id, unique_id)
/// écarte un exemplaire déjà là.
static void armory_build_insert( StringBuf& buf, uint32 user_id, uint32 piece_no, e_armory_piece_state state, const struct item& it,
	uint32 stored_by_account, uint32 stored_by_char, uint32 holder_account, uint32 holder_char, uint32 max_pieces ){
	StringBuf_Clear( &buf );
	StringBuf_AppendStr( &buf,
		"INSERT IGNORE INTO `armory_piece` (`user_id`,`piece_no`,`state`,`nameid`,`unique_id`,`stored_by_account`,`stored_by_char`,"
		"`holder_account`,`holder_char`,"
		"`identify`,`refine`,`attribute`,`card0`,`card1`,`card2`,`card3`,"
		"`option_id0`,`option_val0`,`option_parm0`,`option_id1`,`option_val1`,`option_parm1`,"
		"`option_id2`,`option_val2`,`option_parm2`,`option_id3`,`option_val3`,`option_parm3`,"
		"`option_id4`,`option_val4`,`option_parm4`,`favorite`,`bound`,`enchantgrade`) SELECT " );
	StringBuf_Printf( &buf, "'%u','%u','%u','%u','%" PRIu64 "','%u','%u','%u','%u','%d','%u','%u'",
		user_id, piece_no, static_cast<uint32>( state ), it.nameid, it.unique_id,
		stored_by_account, stored_by_char, holder_account, holder_char,
		static_cast<int32>( it.identify ), static_cast<uint32>( static_cast<uint8>( it.refine ) ), static_cast<uint32>( static_cast<uint8>( it.attribute ) ) );

	for( int32 i = 0; i < MAX_SLOTS; i++ ){
		StringBuf_Printf( &buf, ",'%u'", it.card[i] );
	}

	for( int32 i = 0; i < MAX_ITEM_RDM_OPT; i++ ){
		StringBuf_Printf( &buf, ",'%d','%d','%d'",
			static_cast<int32>( it.option[i].id ), static_cast<int32>( it.option[i].value ), static_cast<int32>( it.option[i].param ) );
	}

	StringBuf_Printf( &buf,
		",'%u','%u','%u' FROM DUAL WHERE (SELECT COUNT(*) FROM `armory_piece` WHERE `user_id`='%u') < '%u'",
		static_cast<uint32>( static_cast<uint8>( it.favorite ) ), static_cast<uint32>( static_cast<uint8>( it.bound ) ), static_cast<uint32>( it.enchantgrade ),
		user_id, max_pieces );
}

/// Supprime la ligne SORTIE qu'aucun set ne cite. Vrai si elle est partie.
/// La base juge dans la requête même : une pièce qu'un set cite garde sa
/// ligne. Une ligne rangée ne part jamais d'ici : elle est la pièce.
static bool armory_drop_unlisted_row( uint32 user_id, uint32 piece_no ){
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

/// Tire le prochain numéro local du compte Moonlight. 0 si la base échoue.
/// Un numéro tiré puis inemployé est perdu, et c'est voulu : aucun ne resert.
static uint32 armory_next_piece_no( uint32 user_id ){
	if( Sql_Query( mmysql_handle,
			"INSERT INTO `armory_account` (`user_id`, `last_piece_no`) VALUES ('%u', LAST_INSERT_ID(1)) "
			"ON DUPLICATE KEY UPDATE `last_piece_no` = LAST_INSERT_ID(`last_piece_no` + 1)",
			user_id ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return 0;
	}

	return static_cast<uint32>( Sql_LastInsertId( mmysql_handle ) );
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

	// La fiche de l'objet, et celle de chaque carte qu'il porte : le même juge
	// que le storage.
	if( !itemdb_canstore( &it, pc_get_group_level( sd ) ) ){
		return ARMORY_NOT_STORABLE;
	}

	return ARMORY_OK;
}

void armory_save_inventory( map_session_data* sd ){
	nullpo_retv( sd );
	chrif_save( sd, CSAVE_INVENTORY );
}

/* ------------------------------------------------------------------------- *
 * Ranger
 * ------------------------------------------------------------------------- */

/**
 * Une requête qui range a échoué : la base l'a-t-elle appliquée quand même ?
 * Une requête validée dont la réponse se perd laisse la ligne « rangée » et la
 * pièce au sac. La ligne se relit donc avant de répondre.
 *
 * Elle a eu lieu si la ligne de cet exemplaire est rangée, par cette session,
 * et porte l'objet du sac. Une ligne pareille qui existait déjà serait une
 * duplication : le sac perd alors sa copie, et c'est ce qu'il faut.
 *
 * @param expected_piece_no le numéro tiré pour une ligne neuve, 0 pour une
 *   pièce qui revient
 * @param piece_no reçoit le numéro de la ligne
 */
static bool armory_deposit_took_place( map_session_data* sd, const struct item& it, uint32 expected_piece_no, uint32& piece_no ){
	s_armory_piece row;

	switch( armory_select_one( sd->status.user_id, "unique_id", it.unique_id, row ) ){
		case ARMORY_READ_FOUND:
			break;
		case ARMORY_READ_NONE:
			return false;
		default:
			ShowError( "armory_deposit: UNKNOWN STATE for unique_id %" PRIu64 " (item %u) of user %u, char %u: the write failed and the row could not be read back. The piece stays in the inventory; check `armory_piece` by hand.\n",
				it.unique_id, it.nameid, sd->status.user_id, sd->status.char_id );
			return false;
	}

	if( row.state != ARMORY_PIECE_STORED || row.item.nameid != it.nameid ||
		row.stored_by_account != sd->status.account_id || row.stored_by_char != sd->status.char_id ||
		( expected_piece_no != 0 && row.piece_no != expected_piece_no ) ){
		return false;
	}

	ShowWarning( "armory_deposit: the write of piece %u (unique_id %" PRIu64 ", item %u) of user %u reported an error but took place; the deposit goes on.\n",
		row.piece_no, it.unique_id, it.nameid, sd->status.user_id );
	piece_no = row.piece_no;

	return true;
}

e_armory_result armory_deposit( map_session_data* sd, int16 inv_index, s_armory_piece* piece, bool save ){
	nullpo_retr( ARMORY_FAIL, sd );

	e_armory_result check = armory_gate( sd );

	if( check == ARMORY_OK ){
		check = armory_check_item( sd, inv_index );
	}

	if( check != ARMORY_OK ){
		return check;
	}

	// Ranger une pièce portée la retire du personnage : sous les refus qu'il
	// rencontrerait en la retirant à la main, et avant de rien écrire.
	if( sd->inventory.u.items_inventory[inv_index].equip != 0 && armory_unequip_locked( sd, inv_index ) ){
		return ARMORY_EQUIP_LOCKED;
	}

	// L'identité se pose AVANT d'écrire : la ligne en a besoin. Si la base
	// refuse ensuite, la pièce garde l'identifiant, ce que toute pièce doit avoir.
	if( sd->inventory.u.items_inventory[inv_index].unique_id == 0 ){
		sd->inventory.u.items_inventory[inv_index].unique_id = pc_generate_unique_id( sd );
	}

	const struct item it = sd->inventory.u.items_inventory[inv_index];
	const uint32 user_id = sd->status.user_id;

	// 1. Une pièce qui REVIENT retrouve sa ligne, donc son numéro et ses sets.
	//    La ligne reprend l'objet tel qu'il revient, `nameid` compris : une
	//    réforme change l'objet d'une pièce sans changer son identité. Une
	//    ligne « sortie » ne vaut pas objet, la reprendre ne duplique rien.
	StringBuf buf;

	StringBuf_Init( &buf );

	//    `piece_no` se réaffecte à lui-même par LAST_INSERT_ID() : la requête
	//    rend ainsi le numéro de la ligne qu'elle a touchée.
	StringBuf_Printf( &buf, "UPDATE `armory_piece` SET `piece_no`=LAST_INSERT_ID(`piece_no`),`state`='%u',`nameid`='%u',", static_cast<uint32>( ARMORY_PIECE_STORED ), it.nameid );
	armory_append_item_assignments( buf, it );
	StringBuf_Printf( &buf,
		",`stored_by_account`='%u',`stored_by_char`='%u',`holder_account`='0',`holder_char`='0',`moved_at`=NOW() "
		"WHERE `user_id`='%u' AND `unique_id`='%" PRIu64 "' AND `state`='%u'",
		sd->status.account_id, sd->status.char_id, user_id, it.unique_id, static_cast<uint32>( ARMORY_PIECE_OUT ) );

	bool returned;
	uint32 piece_no = 0;

	if( Sql_QueryStr( mmysql_handle, StringBuf_Value( &buf ) ) == SQL_SUCCESS ){
		returned = Sql_NumRowsAffected( mmysql_handle ) > 0;

		if( returned ){
			piece_no = static_cast<uint32>( Sql_LastInsertId( mmysql_handle ) );
		}
	}else{
		Sql_ShowDebug( mmysql_handle );

		// La requête a pu être validée et sa réponse perdue : la ligne dirait
		// « rangée » d'une pièce restée au sac.
		if( !armory_deposit_took_place( sd, it, 0, piece_no ) ){
			return ARMORY_FAIL;
		}

		returned = true;
	}

	if( !returned ){
		// 2. Sinon c'est une pièce neuve pour cette armurerie. Les deux refus
		//    courants se lisent d'abord, pour ne pas brûler un numéro ; la
		//    requête d'insertion les juge de nouveau, seule à faire foi.
		const uint32 max_pieces = static_cast<uint32>( battle_config.armory_max_pieces );

		auto refusal = [&]() -> e_armory_result {
			uint32 count = 0;
			uint32 same_unique_id = 0;

			if( !armory_count( user_id, it.unique_id, count, same_unique_id ) ){
				return ARMORY_FAIL;
			}

			if( same_unique_id != 0 ){
				// Le même exemplaire est déjà RANGÉ ici. Il ne peut pas exister
				// deux fois : c'est le signe d'une duplication, à lire.
				ShowWarning( "armory_deposit: DUPLICATE unique_id %" PRIu64 " (item %u, refine %d) refused for user %u, account %u, char %u: this armory already holds that unique_id.\n",
					it.unique_id, it.nameid, static_cast<int32>( it.refine ), user_id, sd->status.account_id, sd->status.char_id );
				return ARMORY_DUPLICATE;
			}

			return count >= max_pieces ? ARMORY_FULL : ARMORY_OK;
		};

		check = refusal();

		if( check != ARMORY_OK ){
			return check;
		}

		piece_no = armory_next_piece_no( user_id );

		if( piece_no == 0 ){
			return ARMORY_FAIL;
		}

		armory_build_insert( buf, user_id, piece_no, ARMORY_PIECE_STORED, it, sd->status.account_id, sd->status.char_id, 0, 0, max_pieces );

		if( Sql_QueryStr( mmysql_handle, StringBuf_Value( &buf ) ) != SQL_SUCCESS ){
			Sql_ShowDebug( mmysql_handle );

			// Même fenêtre : la ligne a pu entrer sans que la réponse revienne.
			// Le numéro vient d'être tiré pour elle seule, il la prouve.
			uint32 written_no = 0;

			if( !armory_deposit_took_place( sd, it, piece_no, written_no ) ){
				return ARMORY_FAIL;
			}
		}else if( Sql_NumRowsAffected( mmysql_handle ) == 0 ){
			// La base a dit non malgré la lecture : elle a changé entre-temps.
			check = refusal();
			return check != ARMORY_OK ? check : ARMORY_FAIL;
		}
	}

	// 3. La base a dit oui : le sac perd la pièce, et seulement maintenant.
	if( pc_delitem( sd, inv_index, 1, 0, 4, LOG_TYPE_STORAGE ) != 0 ){
		// La pièce est restée au sac : la ligne doit le dire, sinon elle
		// existerait deux fois.
		int32 undone;

		if( returned ){
			undone = Sql_Query( mmysql_handle,
				"UPDATE `armory_piece` SET `state`='%u',`holder_account`='%u',`holder_char`='%u',`moved_at`=NOW() "
				"WHERE `user_id`='%u' AND `unique_id`='%" PRIu64 "' AND `state`='%u'",
				static_cast<uint32>( ARMORY_PIECE_OUT ), sd->status.account_id, sd->status.char_id,
				user_id, it.unique_id, static_cast<uint32>( ARMORY_PIECE_STORED ) );
		}else{
			undone = Sql_Query( mmysql_handle,
				"DELETE FROM `armory_piece` WHERE `user_id`='%u' AND `piece_no`='%u' AND `unique_id`='%" PRIu64 "'",
				user_id, piece_no, it.unique_id );
		}

		if( undone != SQL_SUCCESS ){
			Sql_ShowDebug( mmysql_handle );
			ShowError( "armory_deposit: unique_id %" PRIu64 " (item %u) of user %u is BOTH in the armory and in the inventory of char %u: the row could not be undone after a failed pc_delitem.\n",
				it.unique_id, it.nameid, user_id, sd->status.char_id );
		}

		return ARMORY_FAIL;
	}

	if( piece != nullptr && armory_select_one( user_id, "unique_id", it.unique_id, *piece ) != ARMORY_READ_FOUND ){
		// Le geste a eu lieu ; seule sa relecture a échoué. La copie porte ce
		// que la requête a écrit, sous le numéro qu'elle a rendu.
		*piece = {};
		piece->piece_no = piece_no;
		piece->state = ARMORY_PIECE_STORED;
		piece->item = it;
		piece->item.equip = 0;
		piece->stored_by_account = sd->status.account_id;
		piece->stored_by_char = sd->status.char_id;
	}

	if( save ){
		armory_save_inventory( sd );
	}

	return ARMORY_OK;
}

e_armory_result armory_deposit_piece( map_session_data* sd, uint32 piece_no, s_armory_piece* piece, bool save ){
	nullpo_retr( ARMORY_FAIL, sd );

	const e_armory_result check = armory_gate( sd );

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

	if( row.state != ARMORY_PIECE_OUT ){
		return ARMORY_ALREADY_STORED;
	}

	// Le numéro ne désigne qu'une ligne. La pièce se cherche dans le sac de la
	// session, et nulle part ailleurs : armory_deposit() la rattache ensuite à
	// sa ligne par le même `unique_id`.
	const int16 inv_index = armory_find_in_bag( sd, row.item.unique_id );

	if( inv_index < 0 ){
		return ARMORY_NOT_IN_BAG;
	}

	return armory_deposit( sd, inv_index, piece, save );
}

e_armory_result armory_deposit_unworn( map_session_data* sd, uint16 max_pieces, std::vector<s_armory_piece>& stored, uint16& remaining ){
	nullpo_retr( ARMORY_FAIL, sd );

	stored.clear();
	remaining = 0;

	e_armory_result result = armory_gate( sd );

	if( result != ARMORY_OK ){
		return result;
	}

	bool stopped = false;

	for( int16 i = 0; i < MAX_INVENTORY; i++ ){
		if( sd->inventory.u.items_inventory[i].equip != 0 || armory_check_item( sd, i ) != ARMORY_OK ){
			continue;
		}

		if( stopped || stored.size() >= max_pieces ){
			remaining++;
			continue;
		}

		s_armory_piece piece;
		const e_armory_result deposited = armory_deposit( sd, i, &piece, false );

		switch( deposited ){
			case ARMORY_OK:
				stored.push_back( piece );
				break;
			case ARMORY_DUPLICATE:
				// Cette pièce-là ne peut pas entrer ; les autres, si.
				remaining++;
				break;
			default:
				// Le plafond, ou une panne : aucune des suivantes n'entrerait.
				result = deposited;
				stopped = true;
				remaining++;
				break;
		}
	}

	if( !stored.empty() ){
		armory_save_inventory( sd );
	}

	return result;
}

/* ------------------------------------------------------------------------- *
 * Reprendre
 * ------------------------------------------------------------------------- */

e_armory_result armory_withdraw( map_session_data* sd, uint32 piece_no, s_armory_piece* piece, bool save, bool* row_kept ){
	nullpo_retr( ARMORY_FAIL, sd );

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

	switch( armory_select_one( user_id, "piece_no", piece_no, row ) ){
		case ARMORY_READ_FOUND:
			break;
		case ARMORY_READ_NONE:
			return ARMORY_NO_PIECE;
		default:
			return ARMORY_FAIL;
	}

	if( row.state != ARMORY_PIECE_STORED ){
		return ARMORY_PIECE_AWAY;
	}

	// Une pièce n'est jamais à deux endroits : si le sac porte déjà cet
	// exemplaire, la ligne « rangée » en est un second, et il ne sort pas.
	if( armory_find_in_bag( sd, row.item.unique_id ) >= 0 ){
		ShowWarning( "armory_withdraw: DUPLICATE unique_id %" PRIu64 " (item %u): piece %u of user %u is stored AND already in the inventory of char %u - refused.\n",
			row.item.unique_id, row.item.nameid, piece_no, user_id, sd->status.char_id );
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

	// UNE requête, conditionnelle : la ligne passe à « sortie » seulement si
	// elle est rangée MAINTENANT et porte encore l'exemplaire lu.
	if( Sql_Query( mmysql_handle,
			"UPDATE `armory_piece` SET `state`='%u',`holder_account`='%u',`holder_char`='%u',`moved_at`=NOW() "
			"WHERE `user_id`='%u' AND `piece_no`='%u' AND `unique_id`='%" PRIu64 "' AND `state`='%u'",
			static_cast<uint32>( ARMORY_PIECE_OUT ), sd->status.account_id, sd->status.char_id,
			user_id, piece_no, row.item.unique_id, static_cast<uint32>( ARMORY_PIECE_STORED ) ) != SQL_SUCCESS ){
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
				return ARMORY_FAIL;
		}

		if( now.state != ARMORY_PIECE_OUT || now.item.unique_id != row.item.unique_id ||
			now.holder_account != sd->status.account_id || now.holder_char != sd->status.char_id ){
			return ARMORY_FAIL;
		}

		ShowWarning( "armory_withdraw: the write of piece %u of user %u reported an error but took place; the withdrawal goes on.\n", piece_no, user_id );
	}else if( Sql_NumRowsAffected( mmysql_handle ) == 0 ){
		// Lue rangée, refusée à l'écriture : une autre session l'a prise malgré
		// le verrou, ou la table a été modifiée à la main.
		ShowWarning( "armory_withdraw: piece %u of user %u changed between read and write (account %u, char %u) - refused.\n",
			piece_no, user_id, sd->status.account_id, sd->status.char_id );
		return ARMORY_PIECE_AWAY;
	}

	struct item it = row.item;
	const e_additem_result added = pc_additem( sd, &it, 1, LOG_TYPE_STORAGE, it.favorite != 0 );

	if( added != ADDITEM_SUCCESS ){
		// Le sac a refusé : la ligne redevient « rangée », telle qu'elle était.
		bool restored = false;

		if( Sql_Query( mmysql_handle,
				"UPDATE `armory_piece` SET `state`='%u',`holder_account`='0',`holder_char`='0',`moved_at`=NOW() "
				"WHERE `user_id`='%u' AND `piece_no`='%u' AND `unique_id`='%" PRIu64 "' AND `state`='%u'",
				static_cast<uint32>( ARMORY_PIECE_STORED ), user_id, piece_no, row.item.unique_id, static_cast<uint32>( ARMORY_PIECE_OUT ) ) != SQL_SUCCESS ){
			Sql_ShowDebug( mmysql_handle );
		}else{
			restored = Sql_NumRowsAffected( mmysql_handle ) > 0;
		}

		if( !restored ){
			ShowError( "armory_withdraw: piece %u of user %u (unique_id %" PRIu64 ", item %u) is marked OUT but is in NO inventory: pc_additem failed (%d) for char %u and the row could not be restored.\n",
				piece_no, user_id, row.item.unique_id, row.item.nameid, static_cast<int32>( added ), sd->status.char_id );
		}

		return added == ADDITEM_OVERWEIGHT ? ARMORY_OVERWEIGHT : ARMORY_INVENTORY_FULL;
	}

	// La pièce est au sac. Hors set, sa ligne n'a plus rien à tenir ; citée par
	// un set, elle reste, marquée sortie.
	const bool kept = !armory_drop_unlisted_row( user_id, piece_no );

	if( row_kept != nullptr ){
		*row_kept = kept;
	}

	if( piece != nullptr ){
		*piece = row;
		piece->state = ARMORY_PIECE_OUT;
		piece->holder_account = sd->status.account_id;
		piece->holder_char = sd->status.char_id;
	}

	if( save ){
		armory_save_inventory( sd );
	}

	return ARMORY_OK;
}

/* ------------------------------------------------------------------------- *
 * Lire
 * ------------------------------------------------------------------------- */

e_armory_result armory_list( map_session_data* sd, std::vector<s_armory_piece>& pieces ){
	nullpo_retr( ARMORY_FAIL, sd );

	pieces.clear();

	if( sd->status.user_id == 0 ){
		return ARMORY_NO_ACCOUNT;
	}

	// Le nom de qui tient une pièce sortie se lit dans la même requête.
	if( Sql_Query( mmysql_handle,
			"SELECT %s, COALESCE((SELECT `c`.`name` FROM `char` AS `c` WHERE `c`.`char_id` = `armory_piece`.`holder_char`), '') "
			"FROM `armory_piece` WHERE `user_id` = '%u' ORDER BY `piece_no` ASC",
			ARMORY_ROW_COLUMNS, sd->status.user_id ) != SQL_SUCCESS ){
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

		pieces.push_back( piece );
	}

	if( fetched == SQL_ERROR ){
		Sql_ShowDebug( mmysql_handle );
		complete = false;
	}

	Sql_FreeResult( mmysql_handle );

	if( !complete ){
		ShowError( "armory_list: the armory of user %u could not be read whole (%d row(s) read): no list is given.\n",
			sd->status.user_id, static_cast<int32>( pieces.size() ) );
		pieces.clear();
		return ARMORY_FAIL;
	}

	return ARMORY_OK;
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

/// Le nom d'un set tel qu'il s'écrit : sans blanc aux bords, en UTF-8 bien
/// formé, sans caractère de contrôle. Faux s'il est vide ou mal formé ; un
/// caractère coupé par la limite d'octets est mal formé.
static bool armory_set_clean_name( const char* raw, size_t raw_len, char out[ARMORY_SET_NAME_LENGTH + 1] ){
	if( raw == nullptr ){
		return false;
	}

	size_t len = strnlen( raw, std::min( raw_len, static_cast<size_t>( ARMORY_SET_NAME_LENGTH ) ) );
	size_t first = 0;

	while( len > 0 && raw[len - 1] == ' ' ){
		len--;
	}

	while( first < len && raw[first] == ' ' ){
		first++;
	}

	if( first == len ){
		return false;
	}

	const unsigned char* bytes = reinterpret_cast<const unsigned char*>( raw ) + first;
	const size_t count = len - first;

	for( size_t i = 0; i < count; ){
		const unsigned char lead = bytes[i];
		size_t extra;
		uint32 codepoint;
		uint32 smallest;

		if( lead < 0x80 ){
			if( lead < 0x20 || lead == 0x7F ){
				return false;
			}

			i++;
			continue;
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

		if( count - i <= extra ){
			return false;
		}

		for( size_t k = 1; k <= extra; k++ ){
			if( ( bytes[i + k] & 0xC0 ) != 0x80 ){
				return false;
			}

			codepoint = ( codepoint << 6 ) | ( bytes[i + k] & 0x3F );
		}

		// Ni forme trop longue, ni demi-codet, ni contrôle C1, ni hors d'Unicode.
		if( codepoint < smallest || codepoint > 0x10FFFF || ( codepoint >= 0xD800 && codepoint <= 0xDFFF ) || codepoint < 0xA0 ){
			return false;
		}

		i += extra + 1;
	}

	memcpy( out, bytes, count );
	out[count] = '\0';

	return true;
}

/// Lit les sets du compte Moonlight avec leurs places : tous, par rang puis
/// numéro, ou le seul set `set_no` s'il n'est pas nul.
static e_armory_read armory_set_read( uint32 user_id, uint16 set_no, std::vector<s_armory_set>& sets ){
	sets.clear();

	int32 queried;

	if( set_no != 0 ){
		queried = Sql_Query( mmysql_handle,
			"SELECT `set_no`,`kind`,`sort_order`,`job`,`name` FROM `armory_set` WHERE `user_id` = '%u' AND `set_no` = '%u'",
			user_id, static_cast<uint32>( set_no ) );
	}else{
		queried = Sql_Query( mmysql_handle,
			"SELECT `set_no`,`kind`,`sort_order`,`job`,`name` FROM `armory_set` WHERE `user_id` = '%u' ORDER BY `sort_order` ASC, `set_no` ASC",
			user_id );
	}

	if( queried != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return ARMORY_READ_ERROR;
	}

	bool complete = true;
	int32 fetched;

	while( ( fetched = Sql_NextRow( mmysql_handle ) ) == SQL_SUCCESS ){
		char* data[5] = {};
		size_t name_len = 0;

		for( size_t column = 0; column < 5; column++ ){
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

/// Tire le prochain numéro de set du compte Moonlight. 0 si la base échoue.
/// Comme celui d'une pièce, un numéro de set ne resert jamais.
static uint32 armory_next_set_no( uint32 user_id ){
	if( Sql_Query( mmysql_handle,
			"INSERT INTO `armory_account` (`user_id`, `last_set_no`) VALUES ('%u', LAST_INSERT_ID(1)) "
			"ON DUPLICATE KEY UPDATE `last_set_no` = LAST_INSERT_ID(`last_set_no` + 1)",
			user_id ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return 0;
	}

	return static_cast<uint32>( Sql_LastInsertId( mmysql_handle ) );
}

/// Une pièce qu'un set cite, à la place la plus basse où il la cite.
struct s_armory_set_member {
	uint8 slot;
	s_armory_piece row;
	bool acted;   ///< le geste l'a déplacée ou habillée
	bool skipped; ///< le geste la laisse où elle est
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

	for( uint8 slot = 0; slot < ARMORY_SET_SLOTS; slot++ ){
		const uint32 piece_no = set.pieces[slot];

		if( piece_no == 0 || std::find( set.pieces, set.pieces + slot, piece_no ) != set.pieces + slot ){
			continue;
		}

		s_armory_set_member member = {};

		member.slot = slot;

		switch( armory_select_one( user_id, "piece_no", piece_no, member.row ) ){
			case ARMORY_READ_FOUND:
				members.push_back( member );
				break;
			case ARMORY_READ_NONE:
				missing++;
				break;
			default:
				return false;
		}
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
/// devenues est ce que le client doit apprendre.
static void armory_collect_changes( uint32 user_id, const std::vector<uint32>& touched, s_armory_set_changes& changes ){
	for( const uint32 piece_no : touched ){
		s_armory_piece row;

		switch( armory_select_one( user_id, "piece_no", piece_no, row ) ){
			case ARMORY_READ_FOUND:
				changes.pieces.push_back( row );
				break;
			case ARMORY_READ_NONE:
				changes.gone.push_back( piece_no );
				break;
			default:
				ShowWarning( "armory: piece %u of user %u was moved but could not be read back; the client keeps its old state until it reopens.\n", piece_no, user_id );
				break;
		}
	}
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
 * Donne une ligne à la pièce de la place `inv_index` du sac SANS la déplacer :
 * la pièce reste où elle est, et sa ligne naît « sortie », tenue par la
 * session. Une ligne sortie ne vaut pas objet : en créer une ne duplique rien.
 * Une pièce qui a déjà sa ligne sortie la garde.
 *
 * Les refus sont ceux du dépôt : ce qui ne peut pas entrer à l'armurerie ne
 * peut pas non plus y avoir de ligne.
 *
 * @param piece_no reçoit le numéro de la ligne
 * @param created reçoit vrai si la ligne est neuve
 */
static e_armory_result armory_register_out( map_session_data* sd, int16 inv_index, uint32& piece_no, bool& created ){
	piece_no = 0;
	created = false;

	e_armory_result check = armory_check_item( sd, inv_index );

	if( check != ARMORY_OK ){
		return check;
	}

	if( sd->inventory.u.items_inventory[inv_index].unique_id == 0 ){
		sd->inventory.u.items_inventory[inv_index].unique_id = pc_generate_unique_id( sd );
	}

	const struct item it = sd->inventory.u.items_inventory[inv_index];
	const uint32 user_id = sd->status.user_id;
	s_armory_piece row;

	switch( armory_select_one( user_id, "unique_id", it.unique_id, row ) ){
		case ARMORY_READ_FOUND:
			if( row.state != ARMORY_PIECE_OUT ){
				// Rangée ET dans un sac : le même exemplaire à deux endroits.
				ShowWarning( "armory_register_out: DUPLICATE unique_id %" PRIu64 " (item %u): piece %u of user %u is stored AND worn by char %u - left out of the set.\n",
					it.unique_id, it.nameid, row.piece_no, user_id, sd->status.char_id );
				return ARMORY_DUPLICATE;
			}

			piece_no = row.piece_no;
			return ARMORY_OK;
		case ARMORY_READ_NONE:
			break;
		default:
			return ARMORY_FAIL;
	}

	const uint32 max_pieces = static_cast<uint32>( battle_config.armory_max_pieces );
	uint32 count = 0;
	uint32 same_unique_id = 0;

	if( !armory_count( user_id, it.unique_id, count, same_unique_id ) ){
		return ARMORY_FAIL;
	}

	if( count >= max_pieces ){
		return ARMORY_FULL;
	}

	const uint32 new_no = armory_next_piece_no( user_id );

	if( new_no == 0 ){
		return ARMORY_FAIL;
	}

	StringBuf buf;

	StringBuf_Init( &buf );
	armory_build_insert( buf, user_id, new_no, ARMORY_PIECE_OUT, it, 0, 0, sd->status.account_id, sd->status.char_id, max_pieces );

	if( Sql_QueryStr( mmysql_handle, StringBuf_Value( &buf ) ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		// Si la ligne est entrée malgré l'erreur, aucun set ne la cite : elle part.
		armory_drop_unlisted_row( user_id, new_no );
		return ARMORY_FAIL;
	}

	if( Sql_NumRowsAffected( mmysql_handle ) == 0 ){
		// Le plafond a été atteint entre la lecture et l'écriture.
		return ARMORY_FULL;
	}

	piece_no = new_no;
	created = true;

	return ARMORY_OK;
}

e_armory_result armory_set_create( map_session_data* sd, const char* raw_name, size_t raw_name_len, uint8 kind, bool from_worn, s_armory_set& set, s_armory_set_changes& changes ){
	nullpo_retr( ARMORY_FAIL, sd );

	set = {};
	changes = {};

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
	// le set existe. Si le plafond de pièces l'arrête, les lignes déjà nées
	// repartent, et aucun set n'est créé.
	std::vector<std::pair<uint8, uint32>> placed; // place du set, numéro de la pièce
	std::vector<uint32> created_rows;
	std::vector<uint32> touched;

	auto undo = [&](){
		for( const uint32 piece_no : created_rows ){
			armory_drop_unlisted_row( user_id, piece_no );
		}
	};

	if( from_worn ){
		std::vector<int16> seen; // une pièce qui tient deux places n'en reçoit qu'une
		// Un set Costume ne photographie que l'étage Costume.
		const uint8 first_slot = kind == ARMORY_SET_COSTUME ? ARMORY_SET_PLACES : 0;
		bool uid_posed = false;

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
				std::find( seen.begin(), seen.end(), inv_index ) != seen.end() ){
				continue;
			}

			seen.push_back( inv_index );

			const bool had_uid = sd->inventory.u.items_inventory[inv_index].unique_id != 0;
			uint32 piece_no = 0;
			bool created = false;
			const e_armory_result registered = armory_register_out( sd, inv_index, piece_no, created );

			uid_posed = uid_posed || ( !had_uid && sd->inventory.u.items_inventory[inv_index].unique_id != 0 );

			if( registered == ARMORY_FULL || registered == ARMORY_FAIL ){
				undo();
				return registered;
			}

			if( registered != ARMORY_OK ){
				// Ce que l'armurerie refuse n'entre pas dans le set.
				changes.left++;
				continue;
			}

			if( created ){
				created_rows.push_back( piece_no );
			}

			placed.emplace_back( slot, piece_no );
			armory_touch( touched, piece_no );
		}

		// Un identifiant posé à l'instant doit suivre le sac en base : la ligne
		// le porte déjà.
		if( uid_posed ){
			armory_save_inventory( sd );
		}
	}

	const uint32 set_no = armory_next_set_no( user_id );

	if( set_no == 0 || set_no > UINT16_MAX ){
		undo();
		return ARMORY_FAIL;
	}

	// Un set photographié à l'étage Général est fait pour le job qui le porte.
	const uint32 job = ( from_worn && kind == ARMORY_SET_GENERAL ) ? static_cast<uint32>( sd->status.class_ ) : ARMORY_SET_NO_JOB;
	char escaped_name[ARMORY_SET_NAME_LENGTH * 2 + 1];

	Sql_EscapeStringLen( mmysql_handle, escaped_name, name, strlen( name ) );

	// UNE requête, conditionnelle : le set n'entre que sous le plafond.
	if( Sql_Query( mmysql_handle,
			"INSERT INTO `armory_set` (`user_id`,`set_no`,`name`,`kind`,`sort_order`,`job`) "
			"SELECT '%u','%u','%s','%u','%u','%u' FROM DUAL WHERE (SELECT COUNT(*) FROM `armory_set` WHERE `user_id`='%u') < '%u'",
			user_id, set_no, escaped_name, static_cast<uint32>( kind ), set_no, job, user_id, max_sets ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		undo();
		return ARMORY_FAIL;
	}

	if( Sql_NumRowsAffected( mmysql_handle ) == 0 ){
		undo();
		return ARMORY_SETS_FULL;
	}

	if( !placed.empty() ){
		StringBuf buf;

		StringBuf_Init( &buf );
		StringBuf_AppendStr( &buf, "INSERT INTO `armory_set_slot` (`user_id`,`set_no`,`slot`,`piece_no`) VALUES " );

		for( size_t i = 0; i < placed.size(); i++ ){
			StringBuf_Printf( &buf, "%s('%u','%u','%u','%u')", i == 0 ? "" : ",", user_id, set_no, static_cast<uint32>( placed[i].first ), placed[i].second );
		}

		if( Sql_QueryStr( mmysql_handle, StringBuf_Value( &buf ) ) != SQL_SUCCESS ){
			// Un set photographié sans ses places n'est pas ce qui a été demandé.
			Sql_ShowDebug( mmysql_handle );

			if( Sql_Query( mmysql_handle, "DELETE FROM `armory_set_slot` WHERE `user_id`='%u' AND `set_no`='%u'", user_id, set_no ) != SQL_SUCCESS ||
				Sql_Query( mmysql_handle, "DELETE FROM `armory_set` WHERE `user_id`='%u' AND `set_no`='%u'", user_id, set_no ) != SQL_SUCCESS ){
				Sql_ShowDebug( mmysql_handle );
			}

			undo();
			return ARMORY_FAIL;
		}
	}

	changes.moved = static_cast<uint16>( placed.size() );
	armory_collect_changes( user_id, touched, changes );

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

	char escaped_name[ARMORY_SET_NAME_LENGTH * 2 + 1];

	Sql_EscapeStringLen( mmysql_handle, escaped_name, name, strlen( name ) );

	if( Sql_Query( mmysql_handle, "UPDATE `armory_set` SET `name`='%s' WHERE `user_id`='%u' AND `set_no`='%u'",
			escaped_name, user_id, static_cast<uint32>( set_no ) ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return ARMORY_FAIL;
	}

	safestrncpy( set.name, name, sizeof( set.name ) );

	return ARMORY_OK;
}

e_armory_result armory_set_delete( map_session_data* sd, uint16 set_no, s_armory_set_changes& changes ){
	nullpo_retr( ARMORY_FAIL, sd );

	changes = {};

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

	// Les places d'abord : si la seconde requête échoue, il reste un set vide,
	// que le joueur supprime de nouveau, et non des places sans set.
	if( Sql_Query( mmysql_handle, "DELETE FROM `armory_set_slot` WHERE `user_id`='%u' AND `set_no`='%u'", user_id, static_cast<uint32>( set_no ) ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return ARMORY_FAIL;
	}

	bool deleted = true;

	if( Sql_Query( mmysql_handle, "DELETE FROM `armory_set` WHERE `user_id`='%u' AND `set_no`='%u'", user_id, static_cast<uint32>( set_no ) ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		deleted = false;
	}

	// Aucune pièce ne disparaît. Une pièce SORTIE que ce set était seul à citer
	// n'a plus de raison de garder sa ligne.
	for( uint8 slot = 0; slot < ARMORY_SET_SLOTS; slot++ ){
		const uint32 piece_no = set.pieces[slot];

		if( piece_no != 0 && std::find( set.pieces, set.pieces + slot, piece_no ) == set.pieces + slot && armory_drop_unlisted_row( user_id, piece_no ) ){
			changes.gone.push_back( piece_no );
		}
	}

	return deleted ? ARMORY_OK : ARMORY_FAIL;
}

e_armory_result armory_set_place( map_session_data* sd, uint16 set_no, uint8 slot, uint32 piece_no, s_armory_set& set, s_armory_set_changes& changes ){
	nullpo_retr( ARMORY_FAIL, sd );

	set = {};
	changes = {};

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

	const uint32 old_piece_no = set.pieces[slot];

	if( old_piece_no == piece_no ){
		return ARMORY_OK;
	}

	if( piece_no != 0 ){
		// La pièce se relit en base : le numéro ne désigne qu'une ligne de CE
		// compte Moonlight, rangée ou sortie.
		s_armory_piece row;

		switch( armory_select_one( user_id, "piece_no", piece_no, row ) ){
			case ARMORY_READ_FOUND:
				break;
			case ARMORY_READ_NONE:
				return ARMORY_NO_PIECE;
			default:
				return ARMORY_FAIL;
		}

		const std::shared_ptr<item_data> id = item_db.find( row.item.nameid );

		if( id == nullptr ){
			return ARMORY_ITEM_GONE;
		}

		// La fiche de l'objet, pas le personnage : un set sert à tous les
		// personnages du compte.
		if( ( id->equip & bit ) == 0 ){
			return ARMORY_BAD_PLACE;
		}

		// Une pièce tient une place par set, et la requête n'écrit que si le
		// set et la pièce existent encore.
		if( Sql_Query( mmysql_handle, "DELETE FROM `armory_set_slot` WHERE `user_id`='%u' AND `set_no`='%u' AND `piece_no`='%u'",
				user_id, static_cast<uint32>( set_no ), piece_no ) != SQL_SUCCESS ||
			Sql_Query( mmysql_handle,
				"REPLACE INTO `armory_set_slot` (`user_id`,`set_no`,`slot`,`piece_no`) SELECT '%u','%u','%u','%u' FROM DUAL "
				"WHERE EXISTS (SELECT 1 FROM `armory_set` WHERE `user_id`='%u' AND `set_no`='%u') "
				"AND EXISTS (SELECT 1 FROM `armory_piece` WHERE `user_id`='%u' AND `piece_no`='%u')",
				user_id, static_cast<uint32>( set_no ), static_cast<uint32>( slot ), piece_no,
				user_id, static_cast<uint32>( set_no ), user_id, piece_no ) != SQL_SUCCESS ){
			Sql_ShowDebug( mmysql_handle );
			return ARMORY_FAIL;
		}
	}else if( Sql_Query( mmysql_handle, "DELETE FROM `armory_set_slot` WHERE `user_id`='%u' AND `set_no`='%u' AND `slot`='%u'",
			user_id, static_cast<uint32>( set_no ), static_cast<uint32>( slot ) ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return ARMORY_FAIL;
	}

	// La pièce qui tenait la place n'est peut-être plus citée par aucun set.
	if( old_piece_no != 0 && armory_drop_unlisted_row( user_id, old_piece_no ) ){
		changes.gone.push_back( old_piece_no );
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
		if( member.row.state != ARMORY_PIECE_STORED ){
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

	std::vector<uint32> touched;

	for( const s_armory_set_member& member : members ){
		if( member.skipped ){
			continue;
		}

		const e_armory_result withdrawn = armory_withdraw( sd, member.row.piece_no, nullptr, false );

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

	armory_collect_changes( user_id, touched, changes );

	return ARMORY_OK;
}

e_armory_result armory_set_wear( map_session_data* sd, uint16 set_no, bool store_replaced, s_armory_set_changes& changes ){
	nullpo_retr( ARMORY_FAIL, sd );

	changes = {};

	e_armory_result check = armory_gate( sd );

	if( check != ARMORY_OK ){
		return check;
	}

	if( armory_equip_locked( sd ) ){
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

	// 1. Ce qui sort de l'armurerie : les pièces rangées que CE personnage peut
	//    porter. Les autres restent rangées, une pièce non identifiée comprise.
	std::vector<const item_data*> taken;

	for( s_armory_set_member& member : members ){
		if( member.row.state != ARMORY_PIECE_STORED ){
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
		if( member.skipped || member.row.state != ARMORY_PIECE_STORED ){
			continue;
		}

		const e_armory_result withdrawn = armory_withdraw( sd, member.row.piece_no, nullptr, false );

		if( withdrawn != ARMORY_OK ){
			ShowWarning( "armory_set_wear: piece %u of set %u of user %u stayed in the armory (%s).\n",
				member.row.piece_no, static_cast<uint32>( set_no ), user_id, armory_result_name( withdrawn ) );
			member.skipped = true;
			changes.left++;
			continue;
		}

		member.acted = true;
		armory_touch( touched, member.row.piece_no );
	}

	// 4. Chaque pièce du set qui est dans le sac s'enfile, à sa place.
	std::unordered_set<uint64> set_unique_ids;

	for( s_armory_set_member& member : members ){
		if( member.skipped ){
			continue;
		}

		const int16 inv_index = armory_find_in_bag( sd, member.row.item.unique_id );

		if( inv_index < 0 ){
			changes.left++;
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
			changes.left++;
			continue;
		}

		member.acted = true;
		armory_touch( touched, member.row.piece_no );
	}

	// 5. Ce que le set a fait retirer : à l'armurerie si le joueur l'a choisi
	//    et qu'elle l'accepte, sinon au sac, où c'est déjà.
	bool stored_replaced = false;

	for( const int16 inv_index : worn_before ){
		const struct item& it = sd->inventory.u.items_inventory[inv_index];

		if( it.nameid == 0 || it.equip != 0 || ( it.unique_id != 0 && set_unique_ids.count( it.unique_id ) != 0 ) ){
			continue;
		}

		if( !store_replaced ){
			continue;
		}

		s_armory_piece replaced = {};

		if( armory_deposit( sd, inv_index, &replaced, false ) == ARMORY_OK ){
			stored_replaced = true;
			armory_touch( touched, replaced.piece_no );
		}
	}

	for( const s_armory_set_member& member : members ){
		if( member.acted ){
			changes.moved++;
		}
	}

	if( changes.moved != 0 || stored_replaced ){
		armory_save_inventory( sd );
	}

	armory_collect_changes( user_id, touched, changes );

	return ARMORY_OK;
}

e_armory_result armory_set_store( map_session_data* sd, uint16 set_no, s_armory_set_changes& changes ){
	nullpo_retr( ARMORY_FAIL, sd );

	changes = {};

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

	// Ce que la session a du set : les pièces sorties qui sont dans son sac,
	// portées ou non. D'UN BLOC : si l'une est retenue sur le personnage, rien
	// n'est rangé.
	for( s_armory_set_member& member : members ){
		if( member.row.state != ARMORY_PIECE_OUT ){
			member.skipped = true; // déjà rangée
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

	std::vector<uint32> touched;

	for( const s_armory_set_member& member : members ){
		if( member.skipped ){
			continue;
		}

		const int16 inv_index = armory_find_in_bag( sd, member.row.item.unique_id );
		const e_armory_result deposited = inv_index >= 0 ? armory_deposit( sd, inv_index, nullptr, false ) : ARMORY_NOT_IN_BAG;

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

	armory_collect_changes( user_id, touched, changes );

	return ARMORY_OK;
}
