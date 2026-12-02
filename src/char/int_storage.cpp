// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#pragma warning(disable:4800) //forcing value to bool
#include "int_storage.hpp"

#include <cstdlib>
#include <cstring>
#include <memory>

#include <common/malloc.hpp>
#include <common/mmo.hpp>
#include <common/showmsg.hpp>
#include <common/socket.hpp>
#include <common/sql.hpp>
#include <common/storage_entries.hpp>
#include <common/strlib.hpp> // StringBuf

#include "char.hpp"
#include "inter.hpp"
#include "int_guild.hpp"

// [Stingor] Sauvegardes du coffre de compte en cours d'assemblage (0x308c).
static storage_entries::c_assembler storage_save_assembler( "mapif_parse_StorageSaveEntries" );
// Numéro du prochain chargement envoyé en 0x388d.
static uint32 storage_load_transfer_id = 0;

/**
 * Save inventory entries to SQL
 * @param char_id: Character ID to save
 * @param p: Inventory entries
 * @return 0 if success, or error count
 */
int32 inventory_tosql(uint32 char_id, struct s_storage* p)
{
	return char_memitemdata_to_sql(p->u.items_inventory, MAX_INVENTORY, char_id, TABLE_INVENTORY, p->stor_id);
}

/**
 * Save storage entries to SQL
 * @param char_id: Character ID to save
 * @param p: Storage entries
 * @return 0 if success, or error count
 */
int32 storage_tosql(uint32 account_id, struct s_account_storage* p)
{
	// [Stingor] Lot 5 bis : seul le coffre principal porte `partition_id`.
	return char_memitemdata_to_sql(p->items, ARRAYLENGTH(p->items), account_id, TABLE_STORAGE, p->stor_id, p->stor_id == 0 ? p->partition : nullptr);
}

/**
 * Save cart entries to SQL
 * @param char_id: Character ID to save
 * @param p: Cart entries
 * @return 0 if success, or error count
 */
int32 cart_tosql(uint32 char_id, struct s_storage* p)
{
	return char_memitemdata_to_sql(p->u.items_cart, MAX_CART, char_id, TABLE_CART, p->stor_id);
}

/**
 * Fetch inventory entries from table
 * @param char_id: Character ID to fetch
 * @param p: Inventory entries
 * @return True if success, False if failed
 */
bool inventory_fromsql(uint32 char_id, struct s_storage* p)
{
	return char_memitemdata_from_sql( p, MAX_INVENTORY, char_id, TABLE_INVENTORY, p->stor_id );
}

/**
 * Fetch cart entries from table
 * @param char_id: Character ID to fetch
 * @param p: Cart entries
 * @return True if success, False if failed
 */
bool cart_fromsql(uint32 char_id, struct s_storage* p)
{
	return char_memitemdata_from_sql( p, MAX_CART, char_id, TABLE_CART, p->stor_id );
}

/**
 * Fetch storage entries from table
 * @param account_id: Account ID to fetch
 * @param p: Storage entries
 * @param stor_id: Storage ID
 * @return True if success, False if failed
 */
bool storage_fromsql(uint32 account_id, struct s_account_storage* p)
{
	return char_memitemdata_from_sql( p, MAX_STORAGE, account_id, p->stor_id );
}

/**
 * Save guild_storage data to sql
 * @param guild_id: Guild ID to save
 * @param p: Guild Storage entries
 * @return True if success, False if failed
 */
bool guild_storage_tosql(int32 guild_id, struct s_storage* p)
{
	//ShowInfo("Guild Storage has been saved (GID: %d)\n", guild_id);
	return char_memitemdata_to_sql(p->u.items_guild, inter_guild_storagemax(guild_id), guild_id, TABLE_GUILD_STORAGE, p->stor_id);
}

/**
 * Fetch guild_storage entries from table
 * @param guild_id: Guild ID to fetch
 * @param p: Guild Storage entries
 * @return True if success, False if failed
 */
bool guild_storage_fromsql(int32 guild_id, struct s_storage* p)
{
	return char_memitemdata_from_sql( p, inter_guild_storagemax(guild_id), guild_id, TABLE_GUILD_STORAGE, p->stor_id );
}

void inter_storage_checkDB(void) {
	// Checking storage tables
	for( auto storage_table : interServerDb ){
		if (SQL_ERROR == Sql_Query(sql_handle, "SELECT  `id`,`account_id`,`nameid`,`amount`,`equip`,`identify`,`refine`,"
			"`attribute`,`card0`,`card1`,`card2`,`card3`,`option_id0`,`option_val0`,`option_parm0`,`option_id1`,`option_val1`,`option_parm1`,"
			"`option_id2`,`option_val2`,`option_parm2`,`option_id3`,`option_val3`,`option_parm3`,`option_id4`,`option_val4`,`option_parm4`,"
			"`expire_time`,`bound`,`unique_id`,`enchantgrade`"
			" FROM `%s` LIMIT 1;", storage_table.second->table)) {
			Sql_ShowDebug(sql_handle);
		}else{
			Sql_FreeResult(sql_handle);
		}
	}

	// [Stingor] Lot 5 bis : le coffre principal lit et écrit `partition_id`.
	// Sans la colonne, chaque chargement de coffre échouerait : on ne démarre
	// pas. Elle s'ajoute avec la fusion du lot 8 (tools/storage_merge.py) ou
	// sql-files/upgrade_storage_partition.sql.
	std::shared_ptr<s_storage_table> main_storage = interServerDb.find( 0 );

	if( main_storage != nullptr ){
		if( SQL_ERROR == Sql_Query( sql_handle, "SELECT `partition_id`, `favorite` FROM `%s` LIMIT 1;", main_storage->table ) ){
			Sql_ShowDebug( sql_handle );
			ShowFatalError( "The account storage table `%s` lacks `partition_id` or `favorite` (docs/plan-storage-etendu.md, lots 5 and 5 bis): run sql-files/upgrade_storage_partition.sql and sql-files/upgrade_storage_favorite.sql.\n", main_storage->table );
			exit( EXIT_FAILURE );
		}
		Sql_FreeResult( sql_handle );
	}
}

//---------------------------------------------------------
// storage data initialize
void inter_storage_sql_init(void)
{
	inter_storage_checkDB();
	return;
}

// storage data finalize
void inter_storage_sql_final(void)
{
	return;
}

//---------------------------------------------------------
// packet from map server

/**
 * Send guild storage data to the map server
 * @param fd: Map server's fd
 * @param account_id: Account ID requesting
 * @param guild_id: Guild ID requesting
 * @param flag: Additional parameters
 * @return True on success or false on failure
 */
bool mapif_load_guild_storage(int32 fd,uint32 account_id,int32 guild_id, char flag)
{
	if( SQL_ERROR == Sql_Query(sql_handle, "SELECT `guild_id` FROM `%s` WHERE `guild_id`='%d'", schema_config.guild_db, guild_id) )
		Sql_ShowDebug(sql_handle);
	else if( Sql_NumRows(sql_handle) > 0 )
	{// guild exists
		WFIFOHEAD(fd, sizeof(struct s_storage)+13);
		WFIFOW(fd,0) = 0x3818;
		WFIFOW(fd,2) = sizeof(struct s_storage)+13;
		WFIFOL(fd,4) = account_id;
		WFIFOL(fd,8) = guild_id;
		WFIFOB(fd,12) = flag; //1 open storage, 0 don't open
		guild_storage_fromsql(guild_id, (struct s_storage*)WFIFOP(fd,13));
		WFIFOSET(fd, WFIFOW(fd,2));
		return true;
	}
	// guild does not exist
	Sql_FreeResult(sql_handle);
	WFIFOHEAD(fd, 12);
	WFIFOW(fd,0) = 0x3818;
	WFIFOW(fd,2) = 12;
	WFIFOL(fd,4) = account_id;
	WFIFOL(fd,8) = 0;
	WFIFOSET(fd, 12);
	return false;
}

void mapif_save_guild_storage_ack(int32 fd,uint32 account_id,int32 guild_id,int32 fail)
{
	WFIFOHEAD(fd,11);
	WFIFOW(fd,0)=0x3819;
	WFIFOL(fd,2)=account_id;
	WFIFOL(fd,6)=guild_id;
	WFIFOB(fd,10)=fail;
	WFIFOSET(fd,11);
}

//---------------------------------------------------------
// packet from map server

void mapif_parse_LoadGuildStorage(int32 fd)
{
	mapif_load_guild_storage(fd,RFIFOL(fd,2),RFIFOL(fd,6),1);
}

/**
 * Save guild storage data from map server
 * @param fd: Map server's fd
 * @return True on success or false on failure
 */
bool mapif_parse_SaveGuildStorage(int32 fd)
{
	int32 guild_id;
	int32 len;

	guild_id = RFIFOL(fd,8);
	len = RFIFOW(fd,2);

	if( sizeof(struct s_storage) != len - 12 )
	{
		ShowError("inter storage: data size error %" PRIuPTR " != %d\n", sizeof(struct s_storage), len - 12);
	}
	else
	{
		if( SQL_ERROR == Sql_Query(sql_handle, "SELECT `guild_id` FROM `%s` WHERE `guild_id`='%d'", schema_config.guild_db, guild_id) )
			Sql_ShowDebug(sql_handle);
		else if( Sql_NumRows(sql_handle) > 0 )
		{// guild exists
			Sql_FreeResult(sql_handle);
			guild_storage_tosql(guild_id, (struct s_storage*)RFIFOP(fd,12));
			mapif_save_guild_storage_ack(fd, RFIFOL(fd,4), guild_id, 0);
			return false;
		}
		Sql_FreeResult(sql_handle);
	}
	mapif_save_guild_storage_ack(fd, RFIFOL(fd,4), guild_id, 1);
	return true;
}

#ifdef BOUND_ITEMS
/**
 * IZ 0x3856 <account_id>.L <guild_id>.W
 * Tells map-server if the process if complete, unlock the guild storage
 */
void mapif_itembound_ack(int32 fd, int32 account_id, int32 guild_id)
{
	WFIFOHEAD(fd,8);
	WFIFOW(fd,0) = 0x3856;
	WFIFOL(fd,2) = account_id;
	WFIFOW(fd,6) = guild_id;
	WFIFOSET(fd,8);
	char_unset_session_flag(account_id, 1);
}

/**
 * IZ 0x3857 <size>.W <count>.W <guild_id>.W { <item>.?B }.*MAX_INVENTORY
 * Send the retrieved guild bound items to map-server, store them to guild storage.
 * By using this method, stackable items will looks how it should be, and overflowed
 * item's stack won't disturbs the guild storage table and the leftover items (when
 * storage is full) will be discarded.
 * @param fd
 * @param guild_id
 * @param items[]
 * @param count
 * @author [Cydh]
 */
void mapif_itembound_store2gstorage(int32 fd, int32 guild_id, struct item items[], uint16 count) {
	int32 size = 8 + sizeof(struct item) * MAX_INVENTORY, i;

	WFIFOHEAD(fd, size);
	WFIFOW(fd, 0) = 0x3857;
	WFIFOW(fd, 2) = size;
	WFIFOW(fd, 6) = guild_id;
	for (i = 0; i < count && i < MAX_INVENTORY; i++) {
		if (!&items[i])
			continue;
		memcpy(WFIFOP(fd, 8 + (i * sizeof(struct item))), &items[i], sizeof(struct item));
	}
	WFIFOW(fd, 4) = i;
	WFIFOSET(fd, size);
}

/**
 * ZI 0x3056 <char_id>.L <account_id>.L <guild_id>.W
 * Pulls guild bound items for offline characters
 * @author [Akinari]
 */
bool mapif_parse_itembound_retrieve(int32 fd)
{
	StringBuf buf;
	SqlStmt stmt{ *sql_handle };
	uint16 i = 0, count = 0;
	struct item item, items[MAX_INVENTORY];
	int32 j, guild_id = RFIFOW(fd,10);
	uint32 char_id = RFIFOL(fd,2), account_id = RFIFOL(fd,6);

	StringBuf_Init(&buf);

	// Get bound items from player's inventory
	StringBuf_AppendStr(&buf, "SELECT `id`, `nameid`, `amount`, `equip`, `identify`, `refine`, `attribute`, `expire_time`, `bound`, `unique_id`, `enchantgrade`");
	for( j = 0; j < MAX_SLOTS; ++j )
		StringBuf_Printf(&buf, ", `card%d`", j);
	for( j = 0; j < MAX_ITEM_RDM_OPT; ++j ) {
		StringBuf_Printf(&buf, ", `option_id%d`", j);
		StringBuf_Printf(&buf, ", `option_val%d`", j);
		StringBuf_Printf(&buf, ", `option_parm%d`", j);
	}
	StringBuf_Printf(&buf, " FROM `%s` WHERE `char_id`='%d' AND `bound` = %d", schema_config.inventory_db,char_id, BOUND_GUILD);

	if( SQL_ERROR == stmt.PrepareStr(StringBuf_Value(&buf)) ||
		SQL_ERROR == stmt.Execute() )
	{
		SqlStmt_ShowDebug(stmt);
		mapif_itembound_ack(fd,account_id,guild_id);
		return true;
	}

	stmt.BindColumn(0, SQLDT_INT32, &item.id);
	stmt.BindColumn(1, SQLDT_UINT32, &item.nameid);
	stmt.BindColumn(2, SQLDT_INT32, &item.amount);
	stmt.BindColumn(3, SQLDT_UINT32, &item.equip);
	stmt.BindColumn(4, SQLDT_CHAR, &item.identify);
	stmt.BindColumn(5, SQLDT_CHAR, &item.refine);
	stmt.BindColumn(6, SQLDT_CHAR, &item.attribute);
	stmt.BindColumn(7, SQLDT_UINT32, &item.expire_time);
	stmt.BindColumn(8, SQLDT_CHAR, &item.bound);
	stmt.BindColumn(9, SQLDT_ULONGLONG, &item.unique_id);
	stmt.BindColumn(10, SQLDT_INT8, &item.enchantgrade);
	for( j = 0; j < MAX_SLOTS; ++j )
		stmt.BindColumn(11+j, SQLDT_UINT32, &item.card[j]);
	for( j = 0; j < MAX_ITEM_RDM_OPT; ++j ) {
		stmt.BindColumn(11+MAX_SLOTS+j*3, SQLDT_INT16, &item.option[j].id);
		stmt.BindColumn(12+MAX_SLOTS+j*3, SQLDT_INT16, &item.option[j].value);
		stmt.BindColumn(13+MAX_SLOTS+j*3, SQLDT_CHAR, &item.option[j].param);
	}
	memset(&items, 0, sizeof(items));
	while( SQL_SUCCESS == stmt.NextRow() )
		memcpy(&items[count++], &item, sizeof(struct item));
	Sql_FreeResult(sql_handle);

	ShowInfo("Found '" CL_WHITE "%d" CL_RESET "' guild bound item(s) from CID = " CL_WHITE "%d" CL_RESET ", AID = %d, Guild ID = " CL_WHITE "%d" CL_RESET ".\n", count, char_id, account_id, guild_id);
	if (!count) { //No items found - No need to continue
		mapif_itembound_ack(fd,account_id,guild_id);
		return true;
	}

	char_set_session_flag(account_id, 1);

	// Delete bound items from player's inventory
	StringBuf_Clear(&buf);
	StringBuf_Printf(&buf, "DELETE FROM `%s` WHERE `char_id` = %d AND `bound` = %d",schema_config.inventory_db, char_id, BOUND_GUILD);
	if( SQL_ERROR == stmt.PrepareStr(StringBuf_Value(&buf)) ||
		SQL_ERROR == stmt.Execute() )
	{
		SqlStmt_ShowDebug(stmt);
		mapif_itembound_ack(fd,account_id,guild_id);
		return true;
	}

	// Send the deleted items to map-server to store them in guild storage [Cydh]
	mapif_itembound_store2gstorage(fd, guild_id, items, count);

	// Verifies equip bitmasks (see item.equip) and handles the sql statement
#define CHECK_REMOVE(var,mask,token,num) {\
	if ((var)&(mask) && !(j&(num))) {\
		if (j)\
			StringBuf_AppendStr(&buf, ",");\
		StringBuf_AppendStr(&buf, "`"#token"`='0'");\
		j |= (1<<num);\
	}\
}

	StringBuf_Clear(&buf);
	j = 0;
	for (i = 0; i < count && i < MAX_INVENTORY; i++) {
		if (!&items[i] || !items[i].equip)
			continue;
		// Equips can be at more than one slot at the same time
		CHECK_REMOVE(items[i].equip, EQP_HAND_R, weapon, 0);
		CHECK_REMOVE(items[i].equip, EQP_HAND_L, shield, 1);
		CHECK_REMOVE(items[i].equip, EQP_HEAD_TOP|EQP_COSTUME_HEAD_TOP, head_top, 2);
		CHECK_REMOVE(items[i].equip, EQP_HEAD_MID|EQP_COSTUME_HEAD_MID, head_mid, 3);
		CHECK_REMOVE(items[i].equip, EQP_HEAD_LOW|EQP_COSTUME_HEAD_LOW, head_bottom, 4);
		CHECK_REMOVE(items[i].equip, EQP_GARMENT|EQP_COSTUME_GARMENT, robe, 5);
	}

#undef CHECK_REMOVE

	// Update player's view
	if (j) {
		StringBuf buf2;
		StringBuf_Init(&buf2);
		StringBuf_Printf(&buf2, "UPDATE `%s` SET %s WHERE `char_id`='%d'", schema_config.char_db, StringBuf_Value(&buf), char_id);

		if( SQL_ERROR == stmt.PrepareStr(StringBuf_Value(&buf2)) ||
			SQL_ERROR == stmt.Execute() )
		{
			SqlStmt_ShowDebug(stmt);
			mapif_itembound_ack(fd,account_id,guild_id);
			return true;
		}
	}

	char_unset_session_flag(account_id, 1);
	return false;
}
#endif

/*==========================================
 * Storages (Inventory/Storage/Cart)
 *------------------------------------------*/

/**
 * Sending inventory/cart/storage data to player
 * IZ 0x388a <size>.W <type>.B <account_id>.L <result>.B <inventory>.?B
 * @param fd
 * @param account_id
 * @param type
 * @param entries Inventory/cart/storage entries
 * @param result
 */
void mapif_storage_data_loaded(int32 fd, uint32 account_id, char type, const void* entries, size_t entries_size, bool result) {
	uint16 size = (uint16)( entries_size + 10 );

	WFIFOHEAD(fd, size);
	WFIFOW(fd, 0) = 0x388a;
	WFIFOW(fd, 2) = size;
	WFIFOB(fd, 4) = type;
	WFIFOL(fd, 5) = account_id;
	WFIFOB(fd, 9) = result;
	memcpy(WFIFOP(fd, 10), entries, entries_size);
	WFIFOSET(fd, size);
}

/**
 * Tells player if inventory/cart/storage is saved
 * IZ 0x388b <account_id>.L <result>.B <type>.B
 * @param fd
 * @param account_id
 * @param char_id
 * @param success
 * @param type
 * @param stor_id
 * @param transfer_id [Stingor] the 0x308c transfer this acknowledges (0 for inventory and cart)
 * IZ 0x388b <account_id>.L <result>.B <type>.B <storage_id>.B <transfer_id>.L
 */
void mapif_storage_saved(int32 fd, uint32 account_id, uint32 char_id, bool success, char type, uint8 stor_id, uint32 transfer_id = 0) {
	WFIFOHEAD(fd,13);
	WFIFOW(fd, 0) = 0x388b;
	WFIFOL(fd, 2) = account_id;
	WFIFOB(fd, 6) = success;
	WFIFOB(fd, 7) = type;
	WFIFOB(fd, 8) = stor_id;
	WFIFOL(fd, 9) = transfer_id;
	WFIFOSET(fd,13);
}

/**
 * Requested inventory/cart/storage data for a player
 * ZI 0x308a <type>.B <account_id>.L <char_id>.L <storage_id>.B <mode>.B
 * @param fd
 */
bool mapif_parse_StorageLoad(int32 fd) {
	uint32 aid, cid;
	int32 type;
	uint8 stor_id, mode;
	bool res = true;

	type = RFIFOB(fd,2);
	aid = RFIFOL(fd,3);
	cid = RFIFOL(fd,7);
	stor_id = RFIFOB(fd,11);
	mode = RFIFOB(fd, 12);

	// [Stingor] Le coffre de compte part par entrées (0x388d) : seules les cases
	// occupées, en autant de trames qu'il faut. Sur le tas, sa taille suit
	// MAX_STORAGE.
	if( type == TABLE_STORAGE ){
		auto stor = std::make_unique<s_account_storage>();

		stor->stor_id = stor_id;
		res = storage_fromsql(aid, stor.get());
		stor->state.put = (mode&STOR_MODE_PUT) ? 1 : 0;
		stor->state.get = (mode&STOR_MODE_GET) ? 1 : 0;
		storage_entries::send( fd, 0x388d, aid, 0, ++storage_load_transfer_id, res, *stor );
		return true;
	}

	struct s_storage stor;

	memset(&stor, 0, sizeof(struct s_storage));
	stor.stor_id = stor_id;

	//ShowInfo("Loading storage for AID=%d.\n", aid);
	switch (type) {
		case TABLE_INVENTORY: res = inventory_fromsql(cid, &stor); break;
		case TABLE_CART:      res = cart_fromsql(cid, &stor);      break;
		default:
			res = false;
			break;
	}

	stor.state.put = (mode&STOR_MODE_PUT) ? 1 : 0;
	stor.state.get = (mode&STOR_MODE_GET) ? 1 : 0;

	mapif_storage_data_loaded(fd, aid, type, &stor, sizeof(stor), res);
	return true;
}

/**
 * Asking to save player's inventory/cart/storage data
 * ZI 0x308b <size>.W <type>.B <account_id>.L <char_id>.L <entries>.?B
 * @param fd
 */
bool mapif_parse_StorageSave(int32 fd) {
	int32 aid, cid, type;
	bool res = false;

	type = RFIFOB(fd, 4);
	aid = RFIFOL(fd, 5);
	cid = RFIFOL(fd, 9);

	// [Stingor] Le coffre de compte se sauve par entrées (0x308c). Ici, seuls le
	// sac et le chariot, dont la longueur annoncée doit être celle de la
	// structure : une trame d'un map-server bâti avec d'autres plafonds serait
	// recopiée de travers puis écrite en base.
	if( type == TABLE_STORAGE ){
		ShowError( "mapif_parse_StorageSave: account storage received through 0x308b (AID: %d). Rebuild map-server and char-server together.\n", aid );
		mapif_storage_saved( fd, aid, cid, false, type, 0 );
		return true;
	}

	if( RFIFOW( fd, 2 ) - 13 != sizeof( struct s_storage ) ){
		ShowError( "mapif_parse_StorageSave: data size error %d != %" PRIuPTR " (AID: %d, type: %d). Rebuild map-server and char-server together.\n", RFIFOW( fd, 2 ) - 13, sizeof( struct s_storage ), aid, type );
		mapif_storage_saved( fd, aid, cid, false, type, 0 );
		return true;
	}

	struct s_storage stor;

	memcpy(&stor, RFIFOP(fd, 13), sizeof(struct s_storage));

	//ShowInfo("Saving storage data for AID=%d.\n", aid);
	switch(type){
		case TABLE_INVENTORY:
			res = inventory_tosql(cid, &stor) == 0;
			break;
		case TABLE_CART:
			res = cart_tosql(cid, &stor) == 0;
			break;
		default:
			res = false;
			break;
	}
	mapif_storage_saved(fd, aid, cid, res, type, stor.stor_id);
	return true;
}

/**
 * [Stingor] Sauvegarde du coffre de compte, par entrées (lot 2).
 * ZI 0x308c : mise en page dans common/storage_entries.hpp
 * Rien n'est écrit en base avant la dernière trame, et l'accusé ne part
 * qu'après l'écriture SQL.
 */
static bool mapif_parse_StorageSaveEntries( int32 fd ){
	const size_t len = RFIFOW( fd, 2 );
	storage_entries::s_complete done;

	storage_save_assembler.expire( storage_entries::TIMEOUT );

	switch( storage_save_assembler.feed( fd, len, done ) ){
		case storage_entries::FEED_PENDING:
			return true;

		case storage_entries::FEED_ERROR:
			// La sauvegarde n'a pas eu lieu : le map-server garde le coffre « à
			// sauver » et le renverra.
			if( len >= storage_entries::HEAD_SIZE ){
				s_storage_header head;

				memcpy( &head, RFIFOP( fd, storage_entries::OFS_HEADER ), sizeof( head ) );
				mapif_storage_saved( fd, RFIFOL( fd, storage_entries::OFS_AID ), RFIFOL( fd, storage_entries::OFS_CID ), false, TABLE_STORAGE, head.stor_id, RFIFOL( fd, storage_entries::OFS_TRANSFER ) );
			}
			return true;

		case storage_entries::FEED_DONE:
			break;
	}

	if( done.stor->type != TABLE_STORAGE ){
		ShowError( "mapif_parse_StorageSaveEntries: unexpected storage type %d (AID: %u).\n", done.stor->type, done.account_id );
		mapif_storage_saved( fd, done.account_id, done.char_id, false, TABLE_STORAGE, done.stor->stor_id, done.transfer_id );
		return true;
	}

	const bool res = storage_tosql( done.account_id, done.stor.get() ) == 0;

	mapif_storage_saved( fd, done.account_id, done.char_id, res, TABLE_STORAGE, done.stor->stor_id, done.transfer_id );
	return true;
}

/// [Stingor] Un map-server s'est déconnecté : ses sauvegardes incomplètes sont jetées.
void inter_storage_on_mapserver_disconnect( int32 fd ){
	storage_save_assembler.drop_fd( fd );
}


/*==========================================
 * Parse packet from map-server
 *------------------------------------------*/
bool inter_storage_parse_frommap(int32 fd)
{
	switch(RFIFOW(fd,0)){
		case 0x3018: mapif_parse_LoadGuildStorage(fd); break;
		case 0x3019: mapif_parse_SaveGuildStorage(fd); break;
#ifdef BOUND_ITEMS
		case 0x3056: mapif_parse_itembound_retrieve(fd); break;
#endif
		case 0x308a: mapif_parse_StorageLoad(fd); break;
		case 0x308b: mapif_parse_StorageSave(fd); break;
		case 0x308c: mapif_parse_StorageSaveEntries(fd); break;
		default:
			return false;
	}
	return true;
}
