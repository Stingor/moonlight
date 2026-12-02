// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#ifndef STORAGE_HPP
#define STORAGE_HPP

#include <memory>
#include <unordered_map>
#include <vector>

#include <common/cbasetypes.hpp>
#include <common/mmo.hpp>

struct s_storage;
struct item;
class map_session_data;

extern std::unordered_map<uint16, std::shared_ptr<struct s_storage_table>> storage_db;

enum e_storage_add {
	STORAGE_ADD_OK,
	STORAGE_ADD_NOROOM,
	STORAGE_ADD_NOACCESS,
	STORAGE_ADD_INVALID,
	STORAGE_ADD_STACKFULL, ///< [Stingor] aucune pile du même objet n'a la place, et pas de case pour une nouvelle
	STORAGE_ADD_PARTITIONFULL, ///< [Stingor] lot 5 ter : la partition visée n'a plus de case libre
};

/// [Stingor] Lot 5 ter : les opérations du gestionnaire de partitions (CZ 0x0F76).
enum e_storage_partition_op : uint8 {
	STORAGE_PARTITION_OP_CREATE = 1,
	STORAGE_PARTITION_OP_DELETE = 2,
	STORAGE_PARTITION_OP_RESIZE = 3,
	STORAGE_PARTITION_OP_RENAME = 4,
	STORAGE_PARTITION_OP_ICON = 5,
	STORAGE_PARTITION_OP_ORDER = 6,
};

/// [Stingor] Lot 5 ter : le verdict d'une opération (ZC 0x0F75). 🔴 Gravé : le
/// client lit ces numéros.
enum e_storage_partition_result : uint8 {
	STORAGE_PARTITION_OK = 0,
	STORAGE_PARTITION_CLOSED = 1,        ///< le coffre principal n'est pas ouvert
	STORAGE_PARTITION_NO_SLOT = 2,       ///< déjà MAX_STORAGE_PARTITION partitions
	STORAGE_PARTITION_NO_SPACE = 3,      ///< le raw n'a pas cette place à céder
	STORAGE_PARTITION_BELOW_CONTENT = 4, ///< taille sous ce que la partition contient
	STORAGE_PARTITION_UNKNOWN = 5,       ///< partition non définie
	STORAGE_PARTITION_INVALID = 6,       ///< opération inconnue
	STORAGE_PARTITION_UNAVAILABLE = 7,   ///< définitions non lues, ou écriture SQL échouée (R5)
	STORAGE_PARTITION_BUSY = 8,          ///< opérations trop rapprochées (R5)
};

/// Guild storage flags
enum e_guild_storage_flags : uint8 {
	GSTORAGE_OPEN = 0,
	GSTORAGE_STORAGE_ALREADY_OPEN,
	GSTORAGE_ALREADY_OPEN,
	GSTORAGE_NO_GUILD,
	GSTORAGE_NO_STORAGE,
	GSTORAGE_NO_PERMISSION
};

enum e_guild_storage_log : uint16 {
	GUILDSTORAGE_LOG_SUCCESS,
	GUILDSTORAGE_LOG_FINAL_SUCCESS,
	GUILDSTORAGE_LOG_EMPTY,
	GUILDSTORAGE_LOG_FAILED,
};

struct guild_log_entry{
	uint32 id;
	char name[NAME_LENGTH];
	char time[NAME_LENGTH];
	struct item item;
	int32 amount;
};

const char *storage_getName(uint8 id);
bool storage_exists(uint8 id);

int32 storage_delitem(map_session_data* sd, struct s_account_storage *stor, int32 index, int32 amount);
int32 storage_storageopen(map_session_data *sd);
enum e_storage_add storage_storageadd(map_session_data *sd, struct s_account_storage *stor, int32 index, int32 amount);
void storage_storageget(map_session_data *sd, struct s_account_storage *stor, int32 index, int32 amount, bool favorite=false);
enum e_storage_add storage_storageaddfromcart(map_session_data *sd, struct s_account_storage *stor, int32 index, int32 amount);
void storage_add_refused_message(map_session_data& sd, const struct s_account_storage& stor, enum e_storage_add result);
void storage_storagegettocart(map_session_data *sd, struct s_account_storage *stor, int32 index, int32 amount);
void storage_storagesave(map_session_data *sd);
void storage_storageclose(map_session_data *sd);
void storage_sortitem(struct item* items, uint32 size);
void storage_sortitem(struct s_account_storage& stor); // [Stingor] lot 5 bis : partitions comprises
bool storage_partition_move(map_session_data* sd, int32 index, uint8 partition); // [Stingor] lot 5 bis
void storage_partition_select(map_session_data* sd, uint8 partition); // [Stingor] lot 5 bis
bool storage_favorite_set(map_session_data* sd, int32 index, bool favorite); // [Stingor] lot 5 (F1)
void storage_favorite_import(map_session_data* sd, const t_itemid* ids, size_t count); // [Stingor] lot 5 (F1)
// [Stingor] Lot 5 ter : le gestionnaire de partitions.
int32 storage_partition_used(const map_session_data& sd, uint8 p);
int32 storage_partition_capacity(const map_session_data& sd, uint8 p);
void storage_partition_load(map_session_data* sd);
void storage_partition_reconcile(map_session_data* sd);
uint8 storage_partition_edit(map_session_data* sd, uint8 op, uint8 id, uint16 size, uint8 order, uint32 icon, const char* name);
void inventory_sortitem(struct item* items, struct item_data** item_data, uint32 size);


void do_init_storage(void);
void do_final_storage(void);
void do_reconnect_storage(void);
void storage_storage_quit(map_session_data *sd, int32 flag);

struct s_storage* guild2storage(int32 guild_id);
struct s_storage* guild2storage2(int32 guild_id);
void storage_guild_delete(int32 guild_id);
char storage_guild_storageopen(map_session_data *sd);
enum e_guild_storage_log storage_guild_log_read( map_session_data* sd );
bool storage_guild_additem(map_session_data *sd,struct s_storage *stor,struct item *item_data,int32 amount);
bool storage_guild_additem2(struct s_storage* stor, struct item* item, int32 amount);
bool storage_guild_delitem(map_session_data *sd,struct s_storage *stor,int32 n,int32 amount);
void storage_guild_storageadd(map_session_data *sd,int32 index,int32 amount);
void storage_guild_storageget(map_session_data *sd,int32 index,int32 amount, bool favorite=false);
void storage_guild_storageaddfromcart(map_session_data *sd,int32 index,int32 amount);
void storage_guild_storagegettocart(map_session_data *sd,int32 index,int32 amount);
void storage_guild_storageclose(map_session_data *sd);
void storage_guild_storage_quit(map_session_data *sd,int32 flag);
bool storage_guild_storagesave(uint32 account_id, int32 guild_id, int32 flag);
void storage_guild_storagesaved(int32 guild_id); //Ack from char server that guild store was saved.

// Premium Storage [Cydh]
void storage_premiumStorage_open(map_session_data *sd);
bool storage_premiumStorage_load(map_session_data *sd, uint8 num, uint8 mode);
void storage_premiumStorage_save(map_session_data *sd);
void storage_premiumStorage_close(map_session_data *sd);
void storage_premiumStorage_quit(map_session_data *sd);
bool storage_premiumStorage_loading(map_session_data *sd); // [Stingor] un chargement est en vol
void storage_premiumStorage_storeall(map_session_data *sd); // [Stingor] @storeall N
void storage_premiumStorage_storecards(map_session_data *sd); // [Stingor] @storecard

int32 compare_item(struct item *a, struct item *b);

#endif /* STORAGE_HPP */
