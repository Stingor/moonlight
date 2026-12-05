// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "armory.hpp"

#include <cstdlib> // strtoul, strtoull
#include <unordered_map>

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

/// Ce qui interdit de déplacer une pièce : pendant un échange ou avec un
/// storage ouvert, deux conteneurs pourraient ne pas s'accorder sur qui la tient.
static bool armory_is_busy( map_session_data* sd ){
	return pc_istrading2( sd ) || sd->state.storage_flag != 0;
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

		// Le porteur doit être en ligne, tenir encore le verrou ET appartenir
		// toujours à ce compte Moonlight. Sinon l'entrée est périmée, et elle se
		// remplace : map_quit() aurait dû la retirer.
		if( holder != nullptr && armory_is_open( holder ) && holder->status.user_id == sd->status.user_id ){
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

/// Les trois conditions de tout geste qui écrit.
static e_armory_result armory_gate( map_session_data* sd ){
	if( sd->status.user_id == 0 ){
		return ARMORY_NO_ACCOUNT;
	}

	if( !armory_is_open( sd ) ){
		return ARMORY_NOT_OPEN;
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
static bool armory_read_row( s_armory_piece& piece ){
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

	return complete;
}

/// Lit UNE ligne du compte Moonlight, par la condition donnée. Faux si elle
/// n'existe pas ou si la base échoue.
static bool armory_select_one( uint32 user_id, const char* condition_column, uint64 value, s_armory_piece& piece ){
	if( Sql_Query( mmysql_handle,
			"SELECT %s FROM `armory_piece` WHERE `user_id` = '%u' AND `%s` = '%" PRIu64 "'",
			ARMORY_ROW_COLUMNS, user_id, condition_column, value ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return false;
	}

	const bool found = Sql_NextRow( mmysql_handle ) == SQL_SUCCESS && armory_read_row( piece );

	Sql_FreeResult( mmysql_handle );

	return found;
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

e_armory_result armory_deposit( map_session_data* sd, int16 inv_index, s_armory_piece* piece, bool save ){
	nullpo_retr( ARMORY_FAIL, sd );

	e_armory_result check = armory_gate( sd );

	if( check == ARMORY_OK ){
		check = armory_check_item( sd, inv_index );
	}

	if( check != ARMORY_OK ){
		return check;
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

	StringBuf_Printf( &buf, "UPDATE `armory_piece` SET `state`='%u',`nameid`='%u',", static_cast<uint32>( ARMORY_PIECE_STORED ), it.nameid );
	armory_append_item_assignments( buf, it );
	StringBuf_Printf( &buf,
		",`stored_by_account`='%u',`stored_by_char`='%u',`holder_account`='0',`holder_char`='0',`moved_at`=NOW() "
		"WHERE `user_id`='%u' AND `unique_id`='%" PRIu64 "' AND `state`='%u'",
		sd->status.account_id, sd->status.char_id, user_id, it.unique_id, static_cast<uint32>( ARMORY_PIECE_OUT ) );

	if( Sql_QueryStr( mmysql_handle, StringBuf_Value( &buf ) ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return ARMORY_FAIL;
	}

	const bool returned = Sql_NumRowsAffected( mmysql_handle ) > 0;
	uint32 piece_no = 0;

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

		// UNE requête, conditionnelle : la ligne n'entre que sous le plafond, et
		// la clé unique (user_id, unique_id) écarte un exemplaire déjà là.
		StringBuf_Clear( &buf );
		StringBuf_AppendStr( &buf,
			"INSERT IGNORE INTO `armory_piece` (`user_id`,`piece_no`,`state`,`nameid`,`unique_id`,`stored_by_account`,`stored_by_char`,"
			"`identify`,`refine`,`attribute`,`card0`,`card1`,`card2`,`card3`,"
			"`option_id0`,`option_val0`,`option_parm0`,`option_id1`,`option_val1`,`option_parm1`,"
			"`option_id2`,`option_val2`,`option_parm2`,`option_id3`,`option_val3`,`option_parm3`,"
			"`option_id4`,`option_val4`,`option_parm4`,`favorite`,`bound`,`enchantgrade`) SELECT " );
		StringBuf_Printf( &buf, "'%u','%u','%u','%u','%" PRIu64 "','%u','%u','%d','%u','%u'",
			user_id, piece_no, static_cast<uint32>( ARMORY_PIECE_STORED ), it.nameid, it.unique_id,
			sd->status.account_id, sd->status.char_id,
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

		if( Sql_QueryStr( mmysql_handle, StringBuf_Value( &buf ) ) != SQL_SUCCESS ){
			Sql_ShowDebug( mmysql_handle );
			return ARMORY_FAIL;
		}

		if( Sql_NumRowsAffected( mmysql_handle ) == 0 ){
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

	if( piece != nullptr && !armory_select_one( user_id, "unique_id", it.unique_id, *piece ) ){
		// Le geste a eu lieu ; seule sa relecture a échoué.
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

/* ------------------------------------------------------------------------- *
 * Reprendre
 * ------------------------------------------------------------------------- */

e_armory_result armory_withdraw( map_session_data* sd, uint32 piece_no, bool keep_row, s_armory_piece* piece, bool save ){
	nullpo_retr( ARMORY_FAIL, sd );

	e_armory_result check = armory_gate( sd );

	if( check != ARMORY_OK ){
		return check;
	}

	const uint32 user_id = sd->status.user_id;
	s_armory_piece row;

	// La pièce se lit en base, à l'instant : c'est cette lecture qui sera
	// donnée au sac, et la requête d'après vérifie qu'elle vaut encore.
	if( piece_no == 0 || !armory_select_one( user_id, "piece_no", piece_no, row ) ){
		return ARMORY_NO_PIECE;
	}

	if( row.state != ARMORY_PIECE_STORED ){
		return ARMORY_PIECE_AWAY;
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
		return ARMORY_FAIL;
	}

	if( Sql_NumRowsAffected( mmysql_handle ) == 0 ){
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
		if( Sql_Query( mmysql_handle,
				"UPDATE `armory_piece` SET `state`='%u',`holder_account`='0',`holder_char`='0',`moved_at`=NOW() "
				"WHERE `user_id`='%u' AND `piece_no`='%u' AND `unique_id`='%" PRIu64 "' AND `state`='%u'",
				static_cast<uint32>( ARMORY_PIECE_STORED ), user_id, piece_no, row.item.unique_id, static_cast<uint32>( ARMORY_PIECE_OUT ) ) != SQL_SUCCESS ||
			Sql_NumRowsAffected( mmysql_handle ) == 0 ){
			Sql_ShowDebug( mmysql_handle );
			ShowError( "armory_withdraw: piece %u of user %u (unique_id %" PRIu64 ", item %u) is marked OUT but is in NO inventory: pc_additem failed (%d) for char %u and the row could not be restored.\n",
				piece_no, user_id, row.item.unique_id, row.item.nameid, static_cast<int32>( added ), sd->status.char_id );
		}

		return added == ADDITEM_OVERWEIGHT ? ARMORY_OVERWEIGHT : ARMORY_INVENTORY_FULL;
	}

	// La pièce est au sac. Hors set, sa ligne n'a plus rien à tenir.
	if( !keep_row ){
		if( Sql_Query( mmysql_handle,
				"DELETE FROM `armory_piece` WHERE `user_id`='%u' AND `piece_no`='%u' AND `unique_id`='%" PRIu64 "' AND `state`='%u'",
				user_id, piece_no, row.item.unique_id, static_cast<uint32>( ARMORY_PIECE_OUT ) ) != SQL_SUCCESS ){
			// Sans gravité pour la pièce : la ligne reste « sortie », et la pièce
			// la retrouvera si elle revient.
			Sql_ShowDebug( mmysql_handle );
			ShowWarning( "armory_withdraw: the row of piece %u of user %u could not be deleted; it stays marked OUT.\n", piece_no, user_id );
		}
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

	if( Sql_Query( mmysql_handle,
			"SELECT %s FROM `armory_piece` WHERE `user_id` = '%u' ORDER BY `piece_no` ASC",
			ARMORY_ROW_COLUMNS, sd->status.user_id ) != SQL_SUCCESS ){
		Sql_ShowDebug( mmysql_handle );
		return ARMORY_FAIL;
	}

	pieces.reserve( static_cast<size_t>( Sql_NumRows( mmysql_handle ) ) );

	while( Sql_NextRow( mmysql_handle ) == SQL_SUCCESS ){
		s_armory_piece piece;

		if( armory_read_row( piece ) ){
			pieces.push_back( piece );
		}
	}

	Sql_FreeResult( mmysql_handle );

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
	}

	return "?";
}
