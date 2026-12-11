// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "storage.hpp"

#include <algorithm>
#include <numeric>
#include <unordered_set>
#include <vector>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>

#include <common/cbasetypes.hpp>
#include <common/nullpo.hpp>
#include <common/showmsg.hpp>
#include <common/sql.hpp>
#include <common/strlib.hpp>
#include <common/utilities.hpp>

#include "battle.hpp"
#include "chrif.hpp"
#include "clif.hpp"
#include "guild.hpp"
#include "intif.hpp"
#include "itemdb.hpp"
#include "log.hpp"
#include "map.hpp" // map_session_data
#include "packets.hpp"
#include "pc.hpp"
#include "pc_groups.hpp"

static bool storage_partition_has_room( const map_session_data& sd, uint8 p ); // [Stingor] lot 5 ter

/// [Stingor] Lot 5 bis, F1, R5 : le client réécrit une case du coffre principal
/// à chaque ajout (0x0A0A, 0x0B44), qui ne porte ni la partition ni le favori :
/// les deux se redisent. Rien pour les autres coffres.
/// [Stingor] Favoris : quand un dépôt complète une pile du coffre principal, le
/// favori l'emporte. Une pile favorite déposée sur une pile ordinaire la rend
/// favorite ; storage_cell_redit() le dit au client. Les autres coffres ne
/// gardent pas de favori.
static void storage_stack_favorite( map_session_data* sd, struct s_account_storage* stor, int32 i, const struct item& arriving ){
	if( stor == &sd->storage && arriving.favorite )
		stor->items[i].favorite = 1;
}

static void storage_cell_redit( map_session_data* sd, const struct s_account_storage* stor, int32 i ){
	if( stor != &sd->storage )
		return;
	clif_moonclient_storage_partition_cell(sd, i);
	if( stor->items[i].favorite )
		clif_moonclient_storage_favorite(sd, i);
}

using namespace rathena;

std::unordered_map<uint16, std::shared_ptr<struct s_storage_table>> storage_db;

///Databases of guild_storage : int32 guild_id -> struct guild_storage
std::map<int32, struct s_storage> guild_storage_db;

/**
 * Get storage name
 * @param id Storage ID
 * @return Storage name or "Storage" if not found
 **/
const char *storage_getName(uint8 id) {
	std::shared_ptr<struct s_storage_table> storage = util::umap_find( storage_db, (uint16)id );

	if( storage ){
		return storage->name;
	}

	return "Storage";
}

/**
 * Check if storage ID is valid
 * @param id Storage ID
 * @return True:Valid, False:Invalid
 **/
bool storage_exists(uint8 id) {
	return util::umap_find( storage_db, (uint16)id ) != nullptr;
}

/**
 * Storage item comparator (for qsort)
 * sort by itemid and amount
 * @param _i1 : item a
 * @param _i2 : item b
 * @return i1<=>i2
 */
static int32 storage_comp_item(const void *_i1, const void *_i2)
{
	struct item *i1 = (struct item *)_i1;
	struct item *i2 = (struct item *)_i2;

	if (i1->nameid == i2->nameid)
		return 0;
	else if (!(i1->nameid) || !(i1->amount))
		return 1;
	else if (!(i2->nameid) || !(i2->amount))
		return -1;

	return i1->nameid - i2->nameid;
}

/**
 * Sort items by nameid (storage, guild storage, cart).
 * @param items : list of items to sort
 * @param size  : number of items in list
 */
void storage_sortitem(struct item* items, uint32 size)
{
	nullpo_retv(items);

	if( battle_config.client_sort_storage )
		qsort(items, size, sizeof(struct item), storage_comp_item);
}

/**
 * [Stingor] Lot 5 bis : trie le coffre de compte par nameid, ses PARTITIONS
 * avec : la marque d'une case suit la case (s_account_storage::partition).
 * Même ordre que storage_sortitem, mais stable (deux piles du même objet
 * gardent leur ordre relatif).
 */
void storage_sortitem(struct s_account_storage& stor)
{
	if( !battle_config.client_sort_storage )
		return;

	const size_t size = ARRAYLENGTH( stor.items );
	std::vector<uint16> order( size );

	std::iota( order.begin(), order.end(), static_cast<uint16>( 0 ) );
	std::stable_sort( order.begin(), order.end(), [&stor]( uint16 a, uint16 b ){
		return storage_comp_item( &stor.items[a], &stor.items[b] ) < 0;
	} );

	std::vector<struct item> items( stor.items, stor.items + size );
	std::vector<uint8> partitions( stor.partition, stor.partition + size );

	for( size_t i = 0; i < size; ++i ){
		stor.items[i] = items[order[i]];
		stor.partition[i] = partitions[order[i]];
	}
}

/**
 * Sort inventory items by nameid while keeping:
 *   - equipped items anchored (sd->equip_index[] must stay valid)
 *   - sd->inventory_data[] in sync (parallel pointer array)
 * @param items     : sd->inventory.u.items_inventory
 * @param item_data : sd->inventory_data (parallel array, sorted alongside items)
 * @param size      : MAX_INVENTORY
 */
void inventory_sortitem(struct item* items, struct item_data** item_data, uint32 size)
{
	nullpo_retv(items);
	nullpo_retv(item_data);

	if( !battle_config.client_sort_storage )
		return;

	// Collect non-equipped slots and equipped items keep their index so equip_index[] stays valid.
	struct sort_pair {
		struct item      it;
		struct item_data* data;
	};

	std::vector<uint32>     free_pos;
	std::vector<sort_pair>  free_pairs;
	free_pos.reserve(size);
	free_pairs.reserve(size);

	for( uint32 i = 0; i < size; i++ ) {
		if( !items[i].equip ) {
			free_pos.push_back(i);
			free_pairs.push_back({ items[i], item_data[i] });
		}
	}

	std::sort(free_pairs.begin(), free_pairs.end(), [](const sort_pair& a, const sort_pair& b) {
		if( a.it.nameid == b.it.nameid ) return false;
		if( !a.it.nameid || !a.it.amount ) return false;
		if( !b.it.nameid || !b.it.amount ) return true;
		return a.it.nameid < b.it.nameid;
	});

	for( size_t i = 0; i < free_pos.size(); i++ ) {
		items[free_pos[i]]     = free_pairs[i].it;
		item_data[free_pos[i]] = free_pairs[i].data;
	}
}

/**
 * Initiate storage module
 * Called from map.cpp::do_init()
 */
void do_init_storage(void)
{
#ifndef MAP_GENERATOR
	// [Stingor] Le générateur ne touche aucune base : aucun coffre ne s'y ouvre,
	// et il ne vérifie pas la table des partitions.
	// [Stingor] Lot 5 ter : les définitions des partitions se lisent à chaque
	// connexion et s'écrivent à chaque opération. Sans la table, chaque coffre
	// serait mal réconcilié : on ne démarre pas.
	if( SQL_ERROR == Sql_Query( mmysql_handle, "SELECT `account_id` FROM `storage_partition` LIMIT 1" ) ){
		Sql_ShowDebug( mmysql_handle );
		ShowFatalError( "Table `storage_partition` missing (docs/plan-storage-etendu.md, lot 5 ter): run sql-files/upgrade_storage_partition_defs.sql.\n" );
		exit( EXIT_FAILURE );
	}
	Sql_FreeResult( mmysql_handle );
#endif
}

/**
 * Destroy storage module
 * @author : [MC Cameri]
 * Called from map.cpp::do_final()
 */
void do_final_storage(void)
{
	guild_storage_db.clear();
	storage_db.clear();
}

/**
 * Function to be invoked upon server reconnection to char. To save all 'dirty' storages
 * @author [Skotlex]
 */
void do_reconnect_storage(void){
	for( const auto& entry : guild_storage_db ){
		struct s_storage stor = entry.second;

		// Save closed storages.
		if( stor.dirty && stor.status == 0 ){
			storage_guild_storagesave(0, stor.id, 0);
		}
	}
}

/**
 * Player attempt tp open his storage.
 * @param sd : player
 * @return  0:opened, 1:fail, 2:was already open and closed (toggle)
 */
int32 storage_storageopen(map_session_data *sd)
{
	nullpo_ret(sd);

	if (sd->state.storage_flag == 1) {
		storage_storageclose(sd); // toggle: close instead of refusing
		return 2;
	}

	if (sd->state.storage_flag == 3) {
		storage_premiumStorage_close(sd); // toggle alt storage
		return 2;
	}

	if (sd->state.storage_flag) // guild (2)
		return 1;

	// [Stingor] Un storage alternatif est en route : il s'ouvrira à son arrivée,
	// et deux storages ne s'affichent jamais ensemble.
	if (storage_premiumStorage_loading(sd))
		return 1;

	if( !pc_can_give_items(sd) ) { // check is this GM level is allowed to put items to storage
		clif_displaymessage( sd->fd, msg_txt( sd, 246 ) ); // Your GM level doesn't authorize you to perform this action.
		return 1;
	}

	sd->state.storage_flag = 1;
	storage_sortitem(sd->storage);
	clif_moonclient_storage_partition_defs(sd, STORAGE_PARTITION_OK); // [Stingor] lot 5 ter : avant la liste
	clif_storagelist(sd, sd->storage.items, ARRAYLENGTH(sd->storage.items), storage_getName(0));
	clif_updatestorageamount(*sd, sd->storage.amount, sd->storage.max_amount);
	clif_moonclient_storage_prices(sd, sd->storage.items, ARRAYLENGTH(sd->storage.items), true);
	clif_moonclient_storage_partitions(sd, true); // [Stingor] lot 5 bis : après la liste
	// [Stingor] Onglets du viewer : quel storage est ouvert, et lesquels
	// sont accessibles. Envoyé à CHAQUE ouverture, quelle qu'en soit l'origine
	// (commande @storage, script NPC, onglet) — no-op si le client n'est pas vérifié.
	clif_moonclient_storage_list(sd, 0);

	return 0;
}

/**
 * Check if 2 item a and b have same values
 * @param a : item 1
 * @param b : item 2
 * @return 1:same, 0:are different
 */
int32 compare_item(struct item *a, struct item *b)
{
	if( a->nameid == b->nameid &&
		a->identify == b->identify &&
		a->refine == b->refine &&
		a->attribute == b->attribute &&
		a->expire_time == b->expire_time &&
		a->bound == b->bound &&
		a->unique_id == b->unique_id
		)
	{
		int32 i;

		for (i = 0; i < MAX_SLOTS && (a->card[i] == b->card[i]); i++);

		return (i == MAX_SLOTS);
	}

	return 0;
}

/**
 * Check if item can be added to storage
 * @param stor Storage data
 * @param idx Index item from inventory/cart
 * @param items List of items from inventory/cart
 * @param amount Amount of item will be added
 * @param max_num Max inventory/cart
 * @return @see enum e_storage_add
 **/
static enum e_storage_add storage_canAddItem(struct s_account_storage *stor, int32 idx, struct item items[], int32 amount, int32 max_num) {
	if (idx < 0 || idx >= max_num)
		return STORAGE_ADD_INVALID;

	if (items[idx].nameid <= 0)
		return STORAGE_ADD_INVALID; // No item on that spot

	if (amount < 1 || amount > items[idx].amount)
		return STORAGE_ADD_INVALID;

	if (itemdb_ishatched_egg(&items[idx]))
		return STORAGE_ADD_INVALID;

	if (!stor->state.put)
		return STORAGE_ADD_NOACCESS;

	return STORAGE_ADD_OK;
}

/**
 * Check if item can be moved from storage
 * @param stor Storage data
 * @param idx Index from storage
 * @param amount Number of item
 * @return @see enum e_storage_add
 **/
static enum e_storage_add storage_canGetItem(struct s_account_storage *stor, int32 idx, int32 amount) {
	// If last index check is sd->storage_size, if player isn't VIP anymore but there's item, player can't take it
	// Example the storage size when not VIP anymore is 350/300, player still can take the 301st~349th item.
	if( idx < 0 || idx >= ARRAYLENGTH(stor->items) )
		return STORAGE_ADD_INVALID;

	if( stor->items[idx].nameid <= 0 )
		return STORAGE_ADD_INVALID; //Nothing there

	if( amount < 1 || amount > stor->items[idx].amount )
		return STORAGE_ADD_INVALID;

	if (!stor->state.get)
		return STORAGE_ADD_NOACCESS;

	return STORAGE_ADD_OK;
}

/**
 * Make a player add an item to his storage
 * @param sd : player
 * @param stor : Storage data
 * @param item_data : item to add
 * @param amount : quantity of items
 * @param partition : [Stingor] lot 5 bis, the partition the item goes to: it only
 *  stacks with a pile of the SAME partition, and a new slot gets it
 * @return 0:success, 1:failed, 2:storage full, 3:stack limit reached, 4:partition full (lot 5 ter)
 */
static int32 storage_additem(map_session_data* sd, struct s_account_storage *stor, struct item *it, int32 amount, uint8 partition)
{
	struct item_data *data;
	int32 i;

	if( it->nameid == 0 || amount <= 0 )
		return 1;

	data = itemdb_search(it->nameid);

	if( data->stack.storage && amount > data->stack.amount ) // item stack limitation
		return 3;

	if( !itemdb_canstore(it, pc_get_group_level(sd)) ) { // Check if item is storable. [Skotlex]
		clif_displaymessage (sd->fd, msg_txt(sd,264));
		return 1;
	}

	if( (it->bound > BOUND_ACCOUNT) && !pc_can_give_bounded_items(sd) ) {
		clif_displaymessage(sd->fd, msg_txt(sd,294));
		return 1;
	}

	if( itemdb_isstackable2(data) ) { // Stackable
		if( data->stack.storage ) {
			// Pile limitée par l'item_db : comportement d'origine, une seule pile,
			// refus si elle est pleine.
			// [Stingor] Lot 5 bis : la limite vaut pour le COFFRE, pas pour une
			// partition. La pile existante sert, où qu'elle soit rangée (R5) :
			// sinon chaque partition en ouvrirait une, jusqu'à 11 fois la limite.
			for( i = 0; i < stor->max_amount; i++ ) {
				if( compare_item(&stor->items[i], it) ) {
					if( amount > MAX_STORAGE_AMOUNT - stor->items[i].amount || amount > data->stack.amount - stor->items[i].amount )
						return 3;

					stor->items[i].amount += amount;
					storage_stack_favorite(sd, stor, i, *it);
					stor->dirty = true;
					clif_storageitemadded(sd,&stor->items[i],i,amount);
					storage_cell_redit(sd, stor, i);

					return 0;
				}
			}
		} else {
			// [Stingor] Une pile du même objet qui a la place, où qu'elle soit dans
			// le tableau (Max a pu baisser sous le remplissage) : un coffre peut en
			// porter plusieurs (fusion du lot 8, pile pleine). À défaut, une case libre.
			for( i = 0; i < ARRAYLENGTH(stor->items); i++ ) {
				if( compare_item(&stor->items[i], it) && stor->partition[i] == partition
					&& amount <= MAX_STORAGE_AMOUNT - stor->items[i].amount ) {
					stor->items[i].amount += amount;
					storage_stack_favorite(sd, stor, i, *it);
					stor->dirty = true;
					clif_storageitemadded(sd,&stor->items[i],i,amount);
					storage_cell_redit(sd, stor, i);

					return 0;
				}
			}
		}
	}

	if( amount > MAX_STORAGE_AMOUNT )
		return 3;

	if( stor->amount >= stor->max_amount )
		return 2;

	// [Stingor] Lot 5 ter : une case neuve n'entre que si sa partition a la place.
	if( stor == &sd->storage && !storage_partition_has_room( *sd, partition ) )
		return 4;

	// find free slot
	ARR_FIND( 0, stor->max_amount, i, stor->items[i].nameid == 0 );
	if( i >= stor->max_amount )
		return 2;

	// add item to slot
	memcpy(&stor->items[i],it,sizeof(stor->items[0]));
	stor->partition[i] = partition;
	stor->amount++;
	stor->items[i].amount = amount;
	stor->dirty = true;
	clif_storageitemadded(sd,&stor->items[i],i,amount);
	clif_updatestorageamount(*sd, stor->amount, stor->max_amount);
	storage_cell_redit(sd, stor, i);

	return 0;
}

// ═══ [Stingor] Lot 5 ter : le gestionnaire de partitions ═══════════════════
//
// Le coffre de compte est un disque : le raw (partition 0) et jusqu'à
// MAX_STORAGE_PARTITION partitions, chacune avec un quota de cases. Voir
// docs/plan-storage-etendu.md, lot 5 ter.

/// Cases occupées dans la partition `p` du coffre principal.
int32 storage_partition_used( const map_session_data& sd, uint8 p ){
	int32 used = 0;

	for( size_t i = 0; i < ARRAYLENGTH( sd.storage.items ); ++i ){
		if( sd.storage.items[i].nameid != 0 && sd.storage.partition[i] == p )
			++used;
	}
	return used;
}

/// Quota de la partition `p` ; pour le raw, `Max` moins la somme des tailles.
/// Une partition non définie n'a aucune place.
int32 storage_partition_capacity( const map_session_data& sd, uint8 p ){
	if( p > MAX_STORAGE_PARTITION )
		return 0;
	if( p != 0 )
		return sd.storage_partitions[p].defined ? sd.storage_partitions[p].size : 0;

	int32 allotted = 0;

	for( uint8 i = 1; i <= MAX_STORAGE_PARTITION; ++i ){
		if( sd.storage_partitions[i].defined )
			allotted += sd.storage_partitions[i].size;
	}
	return std::max( 0, static_cast<int32>( sd.storage.max_amount ) - allotted );
}

static bool storage_partition_has_room( const map_session_data& sd, uint8 p ){
	return storage_partition_used( sd, p ) < storage_partition_capacity( sd, p );
}

/// @return faux si l'écriture a échoué (R5 : l'opération est alors refusée).
static bool storage_partition_sql_save( const map_session_data& sd, uint8 p ){
	const auto& def = sd.storage_partitions[p];
	char esc_name[NAME_LENGTH * 2 + 1];

	Sql_EscapeStringLen( mmysql_handle, esc_name, def.name, strnlen( def.name, NAME_LENGTH ) );
	if( SQL_ERROR == Sql_Query( mmysql_handle,
			"REPLACE INTO `storage_partition` (`account_id`, `partition_id`, `name`, `icon_item_id`, `size`, `sort_order`) "
			"VALUES ('%u', '%u', '%s', '%u', '%u', '%u')",
			sd.status.account_id, p, esc_name, def.icon_item_id, def.size, def.order ) ){
		Sql_ShowDebug( mmysql_handle );
		return false;
	}
	return true;
}

static bool storage_partition_sql_delete( const map_session_data& sd, uint8 p ){
	if( SQL_ERROR == Sql_Query( mmysql_handle,
			"DELETE FROM `storage_partition` WHERE `account_id` = '%u' AND `partition_id` = '%u'",
			sd.status.account_id, p ) ){
		Sql_ShowDebug( mmysql_handle );
		return false;
	}
	return true;
}

/// [Stingor] R5 : un nom de partition sans caractère de contrôle ni code
/// couleur (^RRGGBB) : il s'affiche tel quel au client.
static void storage_partition_clean_name( char* name ){
	for( char* c = name; *c != '\0'; ++c ){
		if( static_cast<unsigned char>( *c ) < 0x20 || *c == '^' )
			*c = ' ';
	}
}

/// [Stingor] R5 : une icône qui n'existe pas dans l'item_db devient « aucune ».
static uint32 storage_partition_clean_icon( uint32 icon ){
	return ( icon != 0 && item_db.exists( icon ) ) ? icon : 0;
}

/// Les définitions du compte, à la connexion.
void storage_partition_load( map_session_data* sd ){
	nullpo_retv( sd );

	for( auto& def : sd->storage_partitions )
		def = {};
	sd->storage_partitions_loaded = false;

	if( SQL_ERROR == Sql_Query( mmysql_handle,
			"SELECT `partition_id`, `name`, `icon_item_id`, `size`, `sort_order` FROM `storage_partition` WHERE `account_id` = '%u'",
			sd->status.account_id ) ){
		Sql_ShowDebug( mmysql_handle );
		ShowWarning( "storage_partition_load: definitions of account %u not read, the partition manager stays closed for this session.\n", sd->status.account_id );
		return;
	}

	while( SQL_SUCCESS == Sql_NextRow( mmysql_handle ) ){
		char* data[5] = {};

		for( int32 c = 0; c < 5; ++c )
			Sql_GetData( mmysql_handle, c, &data[c], nullptr );
		if( data[0] == nullptr )
			continue;

		const uint32 p = static_cast<uint32>( strtoul( data[0], nullptr, 10 ) );

		if( p == 0 || p > MAX_STORAGE_PARTITION )
			continue;

		auto& def = sd->storage_partitions[p];

		def.defined = true;
		safestrncpy( def.name, data[1] != nullptr ? data[1] : "", sizeof( def.name ) );
		def.icon_item_id = data[2] != nullptr ? static_cast<uint32>( strtoul( data[2], nullptr, 10 ) ) : 0;
		def.size = data[3] != nullptr ? static_cast<uint16>( strtoul( data[3], nullptr, 10 ) ) : 0;
		def.order = data[4] != nullptr ? static_cast<uint8>( strtoul( data[4], nullptr, 10 ) ) : 0;
	}
	Sql_FreeResult( mmysql_handle );
	sd->storage_partitions_loaded = true;
}

/// Le prochain rang d'affichage : après la dernière partition définie.
static uint8 storage_partition_next_order( const map_session_data& sd ){
	uint8 last = 0;

	for( uint8 i = 1; i <= MAX_STORAGE_PARTITION; ++i ){
		if( sd.storage_partitions[i].defined )
			last = std::max( last, static_cast<uint8>( sd.storage_partitions[i].order + 1 ) );
	}
	return last;
}

/// Le coffre principal vient d'arriver : ses marques doivent désigner des
/// partitions définies. Une marque hors plage retombe au raw ; une partition qui
/// porte des cases sans définition (la fusion du lot 8, ou une coupure entre une
/// suppression et la sauvegarde du coffre) reçoit la sienne, taille = son
/// contenu, et rien ne déborde.
void storage_partition_reconcile( map_session_data* sd ){
	nullpo_retv( sd );

	int32 used[MAX_STORAGE_PARTITION + 1] = {};

	for( size_t i = 0; i < ARRAYLENGTH( sd->storage.items ); ++i ){
		if( sd->storage.items[i].nameid == 0 ){
			sd->storage.partition[i] = 0;
			continue;
		}
		if( sd->storage.partition[i] > MAX_STORAGE_PARTITION ){
			sd->storage.partition[i] = 0;
			sd->storage.dirty = true;
		}
		++used[sd->storage.partition[i]];
	}

	// [Stingor] R5 : définitions non lues, on ne sait pas ce qui est en base. Les
	// marques restent (une partition sans définition n'accepte rien de neuf), et
	// rien n'est écrit : la session suivante relira les vraies définitions.
	if( !sd->storage_partitions_loaded ){
		sd->storage_partition = 0;
		return;
	}

	for( uint8 p = 1; p <= MAX_STORAGE_PARTITION; ++p ){
		auto& def = sd->storage_partitions[p];

		if( def.defined ){
			// Une taille sous le contenu (base touchée à la main) remonte au contenu.
			if( def.size < used[p] ){
				def.size = static_cast<uint16>( used[p] );
				storage_partition_sql_save( *sd, p );
			}
			continue;
		}
		if( used[p] == 0 )
			continue;
		def.defined = true;
		def.size = static_cast<uint16>( used[p] );
		def.order = storage_partition_next_order( *sd );
		def.icon_item_id = 0;
		// Sans nom : le client l'appelle « Partition N », et le joueur la nomme.
		def.name[0] = '\0';
		storage_partition_sql_save( *sd, p );
	}

	if( sd->storage_partition > MAX_STORAGE_PARTITION || ( sd->storage_partition != 0 && !sd->storage_partitions[sd->storage_partition].defined ) )
		sd->storage_partition = 0;
}

/**
 * Une opération du gestionnaire, coffre principal OUVERT. Persistée aussitôt
 * (les définitions) ; les marques changées partent avec la sauvegarde du coffre.
 * @return e_storage_partition_result
 */
uint8 storage_partition_edit( map_session_data* sd, uint8 op, uint8 id, uint16 size, uint8 order, uint32 icon, const char* name ){
	nullpo_retr( STORAGE_PARTITION_INVALID, sd );

	if( sd->state.storage_flag != 1 )
		return STORAGE_PARTITION_CLOSED;
	if( !sd->storage_partitions_loaded )
		return STORAGE_PARTITION_UNAVAILABLE;

	char clean_name[NAME_LENGTH];

	safestrncpy( clean_name, name != nullptr ? name : "", sizeof( clean_name ) );
	storage_partition_clean_name( clean_name );
	icon = storage_partition_clean_icon( icon );

	if( op == STORAGE_PARTITION_OP_CREATE ){
		uint8 p = 0;

		for( uint8 i = 1; i <= MAX_STORAGE_PARTITION; ++i ){
			if( !sd->storage_partitions[i].defined ){
				p = i;
				break;
			}
		}
		if( p == 0 )
			return STORAGE_PARTITION_NO_SLOT;
		// Une partition de 0 case serait toujours pleine : au moins une.
		if( size == 0 )
			return STORAGE_PARTITION_INVALID;
		// La place que le raw peut céder : sa capacité moins ce qu'il porte.
		if( size > storage_partition_capacity( *sd, 0 ) - storage_partition_used( *sd, 0 ) )
			return STORAGE_PARTITION_NO_SPACE;

		auto& def = sd->storage_partitions[p];

		def = {};
		def.defined = true;
		def.size = size;
		def.order = storage_partition_next_order( *sd );
		def.icon_item_id = icon;
		safestrncpy( def.name, clean_name, sizeof( def.name ) );
		if( !storage_partition_sql_save( *sd, p ) ){
			def = {};
			return STORAGE_PARTITION_UNAVAILABLE;
		}
		return STORAGE_PARTITION_OK;
	}

	if( id == 0 || id > MAX_STORAGE_PARTITION || !sd->storage_partitions[id].defined )
		return STORAGE_PARTITION_UNKNOWN;

	auto& def = sd->storage_partitions[id];
	// [Stingor] R5 : de quoi tout remettre si une écriture SQL échoue.
	decltype( sd->storage_partitions ) before;

	std::copy( std::begin( sd->storage_partitions ), std::end( sd->storage_partitions ), std::begin( before ) );

	switch( op ){
		case STORAGE_PARTITION_OP_DELETE: {
			// La définition part d'abord : si la base refuse, rien ne bouge.
			if( !storage_partition_sql_delete( *sd, id ) )
				return STORAGE_PARTITION_UNAVAILABLE;

			// Ses objets retournent au raw, qui gagne sa taille : ils y tiennent.
			bool marks_changed = false;
			const bool was_shown = sd->storage_partition == id;

			for( size_t i = 0; i < ARRAYLENGTH( sd->storage.items ); ++i ){
				if( sd->storage.items[i].nameid != 0 && sd->storage.partition[i] == id ){
					sd->storage.partition[i] = 0;
					marks_changed = true;
				}
			}
			def = {};
			if( was_shown )
				sd->storage_partition = 0;
			if( marks_changed ){
				// [Stingor] R5 : sauvé tout de suite. Sinon un numéro recréé avant la
				// sauvegarde reprenait, après une coupure, les cases encore marquées.
				sd->storage.dirty = true;
				storage_storagesave( sd );
			}
			// La partition affichée a pu changer : le client l'apprend même quand
			// aucune marque n'a bougé (partition vide).
			if( marks_changed || was_shown )
				clif_moonclient_storage_partitions( sd, marks_changed );
			return STORAGE_PARTITION_OK;
		}
		case STORAGE_PARTITION_OP_RESIZE: {
			if( size < storage_partition_used( *sd, id ) )
				return STORAGE_PARTITION_BELOW_CONTENT;
			if( size > def.size && size - def.size > storage_partition_capacity( *sd, 0 ) - storage_partition_used( *sd, 0 ) )
				return STORAGE_PARTITION_NO_SPACE;
			def.size = size;
			break;
		}
		case STORAGE_PARTITION_OP_RENAME:
			safestrncpy( def.name, clean_name, sizeof( def.name ) );
			break;
		case STORAGE_PARTITION_OP_ICON:
			def.icon_item_id = icon;
			break;
		case STORAGE_PARTITION_OP_ORDER: {
			// Glisser au rang `order` : les autres se décalent, les rangs restent
			// 0..n-1 sans trou.
			uint8 ids[MAX_STORAGE_PARTITION];
			uint8 n = 0;

			for( uint8 i = 1; i <= MAX_STORAGE_PARTITION; ++i ){
				if( sd->storage_partitions[i].defined && i != id )
					ids[n++] = i;
			}
			std::stable_sort( ids, ids + n, [sd]( uint8 a, uint8 b ){
				return sd->storage_partitions[a].order < sd->storage_partitions[b].order;
			} );

			const uint8 at = std::min( order, n );
			uint8 rank = 0;

			for( uint8 k = 0; k <= n; ++k ){
				const uint8 who = ( k == at ) ? id : ids[k < at ? k : k - 1];

				if( sd->storage_partitions[who].order != rank ){
					sd->storage_partitions[who].order = rank;
					if( who != id && !storage_partition_sql_save( *sd, who ) ){
						std::copy( std::begin( before ), std::end( before ), std::begin( sd->storage_partitions ) );
						return STORAGE_PARTITION_UNAVAILABLE;
					}
				}
				++rank;
			}
			break;
		}
		default:
			return STORAGE_PARTITION_INVALID;
	}

	if( !storage_partition_sql_save( *sd, id ) ){
		std::copy( std::begin( before ), std::end( before ), std::begin( sd->storage_partitions ) );
		return STORAGE_PARTITION_UNAVAILABLE;
	}
	return STORAGE_PARTITION_OK;
}

/**
 * [Stingor] Lot 5 bis : range la case `index` du coffre principal OUVERT dans
 * la partition `partition`. Un objet empilable complète une pile du même objet
 * déjà rangée dans cette partition, et sa case se vide ; sinon seule la marque
 * change, et la case est à sauver. La marque fait foi au prochain dépôt : un
 * objet déposé dans une partition ne s'empile qu'avec une pile de la même.
 * @return true si l'objet est rangé dans la partition
 */
bool storage_partition_move(map_session_data* sd, int32 index, uint8 partition)
{
	nullpo_retr(false, sd);

	if( sd->state.storage_flag != 1 || partition > MAX_STORAGE_PARTITION )
		return false;
	if( index < 0 || index >= ARRAYLENGTH(sd->storage.items) || sd->storage.items[index].nameid == 0 )
		return false;

	if( sd->storage.partition[index] != partition ){
		// [Stingor] Comme un dépôt : un objet empilable complète d'abord une pile
		// du même objet dans la partition visée, qui n'a alors pas besoin d'une
		// case libre. La pile entière passe, ou elle reste une case à part.
		struct item& moved = sd->storage.items[index];
		const struct item_data* data = itemdb_search( moved.nameid );

		if( itemdb_isstackable2( data ) ){
			for( int32 j = 0; j < ARRAYLENGTH(sd->storage.items); ++j ){
				struct item& pile = sd->storage.items[j];

				if( j == index || sd->storage.partition[j] != partition || !compare_item( &pile, &moved ) )
					continue;
				if( moved.amount > MAX_STORAGE_AMOUNT - pile.amount )
					continue;
				if( data->stack.storage && moved.amount > data->stack.amount - pile.amount )
					continue;

				const int32 amount = moved.amount;

				pile.amount += amount;
				storage_stack_favorite( sd, &sd->storage, j, moved );
				sd->storage.dirty = true;
				clif_storageitemadded( sd, &pile, j, amount );
				storage_cell_redit( sd, &sd->storage, j );
				storage_delitem( sd, &sd->storage, index, amount );
				return true;
			}
		}

		// [Stingor] Lot 5 ter : la partition visée doit avoir une case libre.
		if( !storage_partition_has_room( *sd, partition ) ){
			char output[CHAT_SIZE_MAX];

			clif_moonclient_storage_partition_cell(sd, index);
			// [Stingor] R5 : le refus se dit (la case revenait sans explication).
			if( partition == 0 || sd->storage_partitions[partition].defined ){
				safesnprintf(output, sizeof(output), msg_txt(sd, 1886), storage_partition_used(*sd, partition), storage_partition_capacity(*sd, partition)); // Cette partition est pleine (%d/%d).
			}else{
				safesnprintf(output, sizeof(output), msg_txt(sd, 1887), partition); // La partition %d n'existe pas.
			}
			clif_displaymessage(sd->fd, output);
			return false;
		}
		sd->storage.partition[index] = partition;
		sd->storage.dirty = true;
	}
	clif_moonclient_storage_partition_cell(sd, index);
	return true;
}

/**
 * [Stingor] Lot 5 (favoris F1) : la case `index` du coffre principal OUVERT
 * devient favorite, ou ne l'est plus. Un drapeau par pile, gardé en base.
 */
bool storage_favorite_set(map_session_data* sd, int32 index, bool favorite)
{
	nullpo_retr(false, sd);

	if( sd->state.storage_flag != 1 )
		return false;
	if( index < 0 || index >= ARRAYLENGTH(sd->storage.items) || sd->storage.items[index].nameid == 0 )
		return false;

	if( ( sd->storage.items[index].favorite != 0 ) != favorite ){
		sd->storage.items[index].favorite = favorite ? 1 : 0;
		sd->storage.dirty = true;
	}
	clif_moonclient_storage_favorite(sd, index);
	return true;
}

/**
 * [Stingor] Lot 5 (F1) : la reprise des favoris que moonclient gardait par
 * identifiant d'objet. Chaque pile du coffre principal de ces objets devient
 * favorite. Le coffre est en mémoire depuis la connexion : pas besoin qu'il soit
 * ouvert. Rejouable sans effet.
 */
void storage_favorite_import(map_session_data* sd, const t_itemid* ids, size_t count)
{
	nullpo_retv(sd);

	// [Stingor] R5 : un ensemble, pour un coût en O(cases) et non O(cases × ids).
	const std::unordered_set<t_itemid> wanted( ids, ids + count );

	for( size_t i = 0; i < ARRAYLENGTH(sd->storage.items); ++i ){
		struct item& it = sd->storage.items[i];

		if( it.nameid == 0 || it.favorite || wanted.count( it.nameid ) == 0 )
			continue;
		it.favorite = 1;
		sd->storage.dirty = true;
		// Seule la case changée se redit : le coffre entier pesait des centaines de Ko.
		if( sd->state.storage_flag == 1 )
			clif_moonclient_storage_favorite(sd, static_cast<int32>(i));
	}
}

/**
 * [Stingor] Lot 5 bis : la partition affichée, où iront les dépôts. Sans effet
 * sur le contenu ; confirmée au client.
 */
void storage_partition_select(map_session_data* sd, uint8 partition)
{
	nullpo_retv(sd);

	if( partition > MAX_STORAGE_PARTITION || ( partition != 0 && !sd->storage_partitions[partition].defined ) ){
		// [Stingor] R5 : refusée, mais dite : le client revient sur la vraie.
		if( sd->state.storage_flag == 1 )
			clif_moonclient_storage_partitions(sd, false);
		return;
	}
	sd->storage_partition = partition;
	if( sd->state.storage_flag == 1 )
		clif_moonclient_storage_partitions(sd, false);
}

/**
 * Make a player delete an item from his storage
 * @param sd : player
 * @param n : idx on storage to remove the item from
 * @param amount :number of item to remove
 * @return 0:success, 1:fail
 */
int32 storage_delitem(map_session_data* sd, struct s_account_storage *stor, int32 index, int32 amount)
{
	if( stor->items[index].nameid == 0 || stor->items[index].amount < amount )
		return 1;

	stor->items[index].amount -= amount;
	stor->dirty = true;

	if( stor->items[index].amount == 0 ) {
		memset(&stor->items[index],0,sizeof(stor->items[0]));
		stor->partition[index] = 0; // [Stingor] lot 5 bis : l'objet suivant n'en hérite pas
		stor->amount--;
		if( sd->state.storage_flag == 1 || sd->state.storage_flag == 3 )
			clif_updatestorageamount(*sd, stor->amount, stor->max_amount);
	}

	if( sd->state.storage_flag == 1 || sd->state.storage_flag == 3 )
		clif_storageitemremoved( *sd, index, amount );

	return 0;
}

/**
 * Add an item to the storage from the inventory.
 * @param sd : player
 * @param stor : Storage data
 * @param index : inventory index to take the item from
 * @param amount : number of item to take
 * @return STORAGE_ADD_OK on success, else why it failed (nothing is said to the player:
 *  storage_add_refused_message() is for the callers that want it)
 */
/// [Stingor] Lot 5 bis : la partition où va un dépôt. Celle ouverte à l'écran
/// pour le coffre principal ; 0 pour un coffre alternatif, qui n'en a pas.
static uint8 storage_deposit_partition( const map_session_data& sd, const struct s_account_storage& stor ){
	return &stor == &sd.storage ? sd.storage_partition : 0;
}

/// [Stingor] Ce que storage_additem() renvoie, en e_storage_add.
static enum e_storage_add storage_additem_result( int32 code ){
	switch( code ){
		case 0: return STORAGE_ADD_OK;
		case 2: return STORAGE_ADD_NOROOM;
		case 3: return STORAGE_ADD_STACKFULL;
		case 4: return STORAGE_ADD_PARTITIONFULL;
		default: return STORAGE_ADD_INVALID; // 1 : refus déjà expliqué au joueur
	}
}

enum e_storage_add storage_storageadd(map_session_data* sd, struct s_account_storage *stor, int32 index, int32 amount)
{
	enum e_storage_add result;

	nullpo_retr(STORAGE_ADD_INVALID, sd);

	result = storage_canAddItem(stor, index, sd->inventory.u.items_inventory, amount, MAX_INVENTORY);
	if (result == STORAGE_ADD_INVALID)
		return result;
	else if (result == STORAGE_ADD_OK) {
		result = storage_additem_result( storage_additem(sd, stor, &sd->inventory.u.items_inventory[index], amount, storage_deposit_partition(*sd, *stor)) );
		if( result == STORAGE_ADD_OK ){
			pc_delitem(sd,index,amount,0,4,LOG_TYPE_STORAGE);
			return result;
		}
	}

	clif_storageitemremoved( *sd, index, 0 );
	clif_dropitem( *sd, index, 0 );
	return result;
}

/**
 * [Stingor] Tell the player why a deposit he made by hand was refused. The
 * storage functions stay silent: @storeall would otherwise repeat it per item.
 */
void storage_add_refused_message(map_session_data& sd, const struct s_account_storage& stor, enum e_storage_add result)
{
	char output[CHAT_SIZE_MAX];

	switch( result ){
		case STORAGE_ADD_NOROOM:
			safesnprintf(output, sizeof(output), msg_txt(&sd, 1883), stor.amount, stor.max_amount); // Le coffre est plein (%d/%d).
			break;
		case STORAGE_ADD_STACKFULL:
			safestrncpy(output, msg_txt(&sd, 1884), sizeof(output)); // Le coffre n'accepte pas davantage de cet objet.
			break;
		case STORAGE_ADD_PARTITIONFULL: {
			const uint8 p = sd.storage_partition;

			safesnprintf(output, sizeof(output), msg_txt(&sd, 1886), storage_partition_used(sd, p), storage_partition_capacity(sd, p)); // Cette partition est pleine (%d/%d).
			break;
		}
		default:
			return;
	}
	clif_displaymessage(sd.fd, output);
}

/**
 * Retrieve an item from the storage into inventory
 * @param sd : player
 * @param index : storage index to take the item from
 * @param amount : number of item to take
 * @return 0:fail, 1:success
 */
/**
 * [Stingor] How many of `it` a bag (inventory or cart) still accepts: MAX_AMOUNT (or the
 * item_db stack limit) minus the bag's stack of the same item, or the whole of it for a new
 * slot. A storage stack goes up to MAX_STORAGE_AMOUNT, a bag stack only to MAX_AMOUNT: the
 * withdrawal is cut down to this, the rest stays in storage. Same matching as pc_additem()
 * and pc_cart_additem().
 * @param bag_expire_zero : the bag stack must not be a rental (pc_additem() checks it)
 */
static int32 storage_bag_room( const struct item* bag, int32 size, const struct item& it, bool stack_limited, bool bag_expire_zero ){
	const item_data* data = itemdb_search( it.nameid );
	int32 cap = MAX_AMOUNT;

	if( stack_limited )
		cap = min( cap, (int32)data->stack.amount );

	if( !itemdb_isstackable2( data ) || it.expire_time != 0 )
		return cap;

	for( int32 i = 0; i < size; i++ ){
		const struct item& b = bag[i];

		if( b.nameid == it.nameid && b.bound == it.bound && b.unique_id == it.unique_id
			&& ( !bag_expire_zero || b.expire_time == 0 )
			&& memcmp( b.card, it.card, sizeof( it.card ) ) == 0 )
			return max( 0, cap - b.amount );
	}

	return cap;
}

void storage_storageget(map_session_data *sd, struct s_account_storage *stor, int32 index, int32 amount, bool favorite)
{
	unsigned char flag = 0;
	enum e_storage_add result;

	nullpo_retv(sd);

	result = storage_canGetItem(stor, index, amount);
	if (result != STORAGE_ADD_OK)
		return;

	// [Stingor] Une pile du coffre peut dépasser ce que le sac accepte : le
	// retrait se ramène à la place du sac, le reste demeure. Sans place du tout,
	// la quantité demandée passe telle quelle et pc_additem dit pourquoi.
	{
		const struct item_data* data = itemdb_search( stor->items[index].nameid );
		int32 room = storage_bag_room( sd->inventory.u.items_inventory, MAX_INVENTORY, stor->items[index], data->stack.inventory, true );

		if( room > 0 && amount > room )
			amount = room;
	}

	// [Stingor] Lot 5 (F1) : le favori suit l'objet, du coffre au sac comme du
	// sac au coffre (memcpy de storage_additem).
	if ((flag = pc_additem(sd,&stor->items[index],amount,LOG_TYPE_STORAGE, favorite || stor->items[index].favorite)) == ADDITEM_SUCCESS)
		storage_delitem(sd,stor,index,amount);
	else {
		clif_storageitemremoved( *sd, index, 0 );
		clif_additem(sd,0,0,flag);
	}
}

/**
 * Move an item from cart to storage.
 * @param sd : player
 * @param stor : Storage data
 * @param index : cart index to take the item from
 * @param amount : number of item to take
 * @return 0:fail, 1:success
 */
enum e_storage_add storage_storageaddfromcart(map_session_data *sd, struct s_account_storage *stor, int32 index, int32 amount)
{
	enum e_storage_add result;
	nullpo_retr(STORAGE_ADD_INVALID, sd);

	if (sd->state.prevend) {
		return STORAGE_ADD_INVALID;
	}

	result = storage_canAddItem(stor, index, sd->cart.u.items_cart, amount, MAX_CART);
	if (result == STORAGE_ADD_INVALID)
		return result;
	else if (result == STORAGE_ADD_OK) {
		result = storage_additem_result( storage_additem(sd, stor, &sd->cart.u.items_cart[index], amount, storage_deposit_partition(*sd, *stor)) );
		if( result == STORAGE_ADD_OK ){
			pc_cart_delitem(sd,index,amount,0,LOG_TYPE_STORAGE);
			return result;
		}
	}

	clif_storageitemremoved( *sd, index, 0 );
	clif_dropitem( *sd, index, 0 );
	return result;
}

/**
 * Get from Storage to the Cart inventory
 * @param sd : player
 * @param stor : Storage data
 * @param index : storage index to take the item from
 * @param amount : number of item to take
 * @return 0:fail, 1:success
 */
void storage_storagegettocart(map_session_data* sd, struct s_account_storage *stor, int32 index, int32 amount)
{
	unsigned char flag = 0;
	enum e_storage_add result;

	nullpo_retv(sd);
	
	if (sd->state.prevend) {
		return;
	}

	result = storage_canGetItem(stor, index, amount);
	if (result != STORAGE_ADD_OK)
		return;

	// [Stingor] Même règle que storage_storageget, vers le chariot.
	{
		const struct item_data* data = itemdb_search( stor->items[index].nameid );
		int32 room = storage_bag_room( sd->cart.u.items_cart, MAX_CART, stor->items[index], data->stack.cart, false );

		if( room > 0 && amount > room )
			amount = room;
	}

	if ((flag = pc_cart_additem(sd,&stor->items[index],amount,LOG_TYPE_STORAGE)) == 0)
		storage_delitem(sd,stor,index,amount);
	else {
		clif_storageitemremoved( *sd, index, 0 );
		if (flag == ADDITEM_INVALID)
			clif_cart_additem_ack( *sd, ADDITEM_TO_CART_FAIL_WEIGHT );
		else
			clif_cart_additem_ack( *sd, ADDITEM_TO_CART_FAIL_COUNT );
	}
}

/**
 * Request to save storage
 * @param sd: Player who has the storage
 */
void storage_storagesave(map_session_data *sd)
{
	nullpo_retv(sd);

	intif_storage_save(sd, &sd->storage);
}

/**
 * Make player close his storage
 * @param sd: Player who has the storage
 * @author [massdriller] / modified by [Valaris]
 */
void storage_storageclose(map_session_data *sd)
{
	nullpo_retv(sd);

	if (sd->storage.dirty) {
		if (save_settings&CHARSAVE_STORAGE)
			chrif_save(sd, CSAVE_INVENTORY|CSAVE_CART);
		else
			storage_storagesave(sd);
	}
	
	if( sd->state.storage_flag == 1 ){
		sd->state.storage_flag = 0;
		clif_storageclose( *sd );
	}
}

/**
 * Force closing the storage for player without displaying result
 * (example when quitting the game)
 * @param sd : player to close storage
 * @param flag :
 *  1: Character is quitting
 *	2(x): Character is changing map-servers 
 */
void storage_storage_quit(map_session_data* sd, int32 flag)
{
	nullpo_retv(sd);

	if (save_settings&CHARSAVE_STORAGE)
		chrif_save(sd, CSAVE_INVENTORY|CSAVE_CART);
	else
		storage_storagesave(sd);
}

/**
 * Retrieve the guild_storage of a guild
 * will create a new storage if none found for the guild
 * @param guild_id : id of the guild
 * @return s_storage
 */
struct s_storage *guild2storage(int32 guild_id)
{
	struct s_storage *gs;

	if (guild_search(guild_id) == nullptr)
		return nullptr;

	gs = guild2storage2(guild_id);
	
	if( gs == nullptr ){
		gs = &guild_storage_db[guild_id];
		gs->id = guild_id;
		gs->type = TABLE_GUILD_STORAGE;
	}

	return gs;
}

/**
 * See if the guild_storage exist in db and fetch it if it's the case
 * @author : [Skotlex]
 * @param guild_id : guild_id to search the storage
 * @return s_storage or nullptr
 */
struct s_storage *guild2storage2(int32 guild_id){
	return util::map_find( guild_storage_db, guild_id );
}

/**
 * Delete a guild_storage and remove it from db
 * @param guild_id : guild to remove the storage from
 */
void storage_guild_delete(int32 guild_id)
{
	guild_storage_db.erase(guild_id);
}

/**
 * Attempt to open guild storage for player
 * @param sd : player
 * @return 0 : success, 1 : fail, 2 : no guild found
 */
char storage_guild_storageopen(map_session_data* sd)
{
	struct s_storage *gstor;

	nullpo_ret(sd);

	if(sd->status.guild_id <= 0)
		return GSTORAGE_NO_GUILD;

#ifdef OFFICIAL_GUILD_STORAGE
	uint16 level = guild_checkskill(sd->guild->guild, GD_GUILD_STORAGE);

	if (level == 0)
		return GSTORAGE_NO_STORAGE; // Can't open storage if the guild has not learned the skill

	uint16 max = 100 + level * 100; // Lv1..5 => 200..600
#endif

	if (sd->state.storage_flag == 2)
		return GSTORAGE_ALREADY_OPEN; // Guild storage already open.
	else if (sd->state.storage_flag)
		return GSTORAGE_STORAGE_ALREADY_OPEN; // Can't open both storages at a time.
	else if (storage_premiumStorage_loading(sd))
		return GSTORAGE_STORAGE_ALREADY_OPEN; // [Stingor] Un storage alternatif est en route : il s'ouvrira à son arrivée.

#if PACKETVER >= 20140205
	int32 pos;

	if ((pos = guild_getposition(*sd)) < 0 || !(sd->guild->guild.position[pos].mode&GUILD_PERM_STORAGE))
		return GSTORAGE_NO_PERMISSION; // Guild member doesn't have permission
#endif

	if( !pc_can_give_items(sd) ) { //check is this GM level can open guild storage and store items [Lupus]
		clif_displaymessage( sd->fd, msg_txt( sd, 246 ) ); // Your GM level doesn't authorize you to perform this action.
		return GSTORAGE_ALREADY_OPEN;
	}

	if((gstor = guild2storage2(sd->status.guild_id)) == nullptr
#ifdef OFFICIAL_GUILD_STORAGE
		|| (gstor->max_amount != max)
#endif
	) {
		intif_request_guild_storage(sd->status.account_id,sd->status.guild_id);
		return GSTORAGE_OPEN;
	}

	if( gstor && gstor->max_amount == 0 ) { // [Stingor] debug gstorage à 0
        storage_guild_delete(sd->status.guild_id);
		intif_request_guild_storage(sd->status.account_id,sd->status.guild_id);
		return GSTORAGE_OPEN;
	}

	if(gstor->status)
		return GSTORAGE_ALREADY_OPEN;

	if( gstor->lock )
		return GSTORAGE_ALREADY_OPEN;

	gstor->status = true;
	sd->state.storage_flag = 2;
	storage_sortitem(gstor->u.items_guild, ARRAYLENGTH(gstor->u.items_guild));
	clif_storagelist(sd, gstor->u.items_guild, ARRAYLENGTH(gstor->u.items_guild), "Guild Storage");
	clif_updatestorageamount(*sd, gstor->amount, gstor->max_amount);
	clif_moonclient_storage_prices(sd, gstor->u.items_guild, ARRAYLENGTH(gstor->u.items_guild), true);

	return GSTORAGE_OPEN;
}

void storage_guild_log( map_session_data* sd, struct item* item, int32 amount ){
	int32 i;
	SqlStmt stmt{ *mmysql_handle };
	StringBuf buf;
	StringBuf_Init(&buf);

	StringBuf_Printf(&buf, "INSERT INTO `%s` (`time`, `guild_id`, `char_id`, `name`, `nameid`, `amount`, `identify`, `refine`, `attribute`, `unique_id`, `bound`, `enchantgrade`", guild_storage_log_table);
	for (i = 0; i < MAX_SLOTS; ++i)
		StringBuf_Printf(&buf, ", `card%d`", i);
	for (i = 0; i < MAX_ITEM_RDM_OPT; ++i) {
		StringBuf_Printf(&buf, ", `option_id%d`", i);
		StringBuf_Printf(&buf, ", `option_val%d`", i);
		StringBuf_Printf(&buf, ", `option_parm%d`", i);
	}
	StringBuf_Printf(&buf, ") VALUES(NOW(),'%u','%u', '%s', '%u', '%d','%d','%d','%d','%" PRIu64 "','%d','%d'",
		sd->status.guild_id, sd->status.char_id, sd->status.name, item->nameid, amount, item->identify, item->refine,item->attribute, item->unique_id, item->bound, item->enchantgrade);

	for (i = 0; i < MAX_SLOTS; i++)
		StringBuf_Printf(&buf, ",'%u'", item->card[i]);
	for (i = 0; i < MAX_ITEM_RDM_OPT; i++)
		StringBuf_Printf(&buf, ",'%d','%d','%d'", item->option[i].id, item->option[i].value, item->option[i].param);
	StringBuf_Printf(&buf, ")");

	if (SQL_SUCCESS != stmt.PrepareStr(StringBuf_Value(&buf)) || SQL_SUCCESS != stmt.Execute())
		SqlStmt_ShowDebug(stmt);
}

enum e_guild_storage_log storage_guild_log_read_sub( map_session_data* sd, std::vector<struct guild_log_entry>& log, uint32 max ){
	StringBuf buf;
	int32 j;

	StringBuf_Init(&buf);

	StringBuf_AppendStr(&buf, "SELECT `id`, `time`, `name`, `amount`");
	StringBuf_AppendStr(&buf, " , `nameid`, `identify`, `refine`, `attribute`, `expire_time`, `bound`, `unique_id`, `enchantgrade`");
	for (j = 0; j < MAX_SLOTS; ++j)
		StringBuf_Printf(&buf, ", `card%d`", j);
	for (j = 0; j < MAX_ITEM_RDM_OPT; ++j) {
		StringBuf_Printf(&buf, ", `option_id%d`", j);
		StringBuf_Printf(&buf, ", `option_val%d`", j);
		StringBuf_Printf(&buf, ", `option_parm%d`", j);
	}
	StringBuf_Printf(&buf, " FROM `%s` WHERE `guild_id`='%u'", guild_storage_log_table, sd->status.guild_id );
	StringBuf_Printf(&buf, " ORDER BY `time` DESC LIMIT %u", max);

	SqlStmt stmt{ *mmysql_handle };
	if( SQL_ERROR == stmt.PrepareStr(StringBuf_Value(&buf)) ||
		SQL_ERROR == stmt.Execute() )
	{
		SqlStmt_ShowDebug(stmt);

		return GUILDSTORAGE_LOG_FAILED;
	}

	struct guild_log_entry entry;

	// General data
	stmt.BindColumn(0, SQLDT_UINT32, &entry.id);
	stmt.BindColumn(1, SQLDT_STRING, &entry.time, sizeof(entry.time));
	stmt.BindColumn(2, SQLDT_STRING, &entry.name, sizeof(entry.name));
	stmt.BindColumn(3, SQLDT_INT32, &entry.amount);

	// Item data
	stmt.BindColumn(4, SQLDT_UINT32, &entry.item.nameid);
	stmt.BindColumn(5, SQLDT_CHAR, &entry.item.identify);
	stmt.BindColumn(6, SQLDT_CHAR, &entry.item.refine);
	stmt.BindColumn(7, SQLDT_CHAR, &entry.item.attribute);
	stmt.BindColumn(8, SQLDT_UINT32, &entry.item.expire_time);
	stmt.BindColumn(9, SQLDT_UINT32, &entry.item.bound);
	stmt.BindColumn(10, SQLDT_UINT64, &entry.item.unique_id);
	stmt.BindColumn(11, SQLDT_INT8, &entry.item.enchantgrade);
	for( j = 0; j < MAX_SLOTS; ++j )
		stmt.BindColumn(12+j, SQLDT_UINT32, &entry.item.card[j]);
	for( j = 0; j < MAX_ITEM_RDM_OPT; ++j ) {
		stmt.BindColumn(12+MAX_SLOTS+j*3, SQLDT_INT16, &entry.item.option[j].id);
		stmt.BindColumn(12+MAX_SLOTS+j*3+1, SQLDT_INT16, &entry.item.option[j].value);
		stmt.BindColumn(12+MAX_SLOTS+j*3+2, SQLDT_CHAR, &entry.item.option[j].param);
	}

	log.reserve(max);

	while( SQL_SUCCESS == stmt.NextRow() ){
		log.push_back( entry );
	}

	Sql_FreeResult(mmysql_handle);

	if( log.empty() ){
		return GUILDSTORAGE_LOG_EMPTY;
	}

	return GUILDSTORAGE_LOG_FINAL_SUCCESS;
}

enum e_guild_storage_log storage_guild_log_read( map_session_data* sd ){
	std::vector<struct guild_log_entry> log;

	enum e_guild_storage_log ret = storage_guild_log_read_sub( sd, log, MAX_GUILD_STORAGE_LOG_PACKET );

	clif_guild_storage_log( *sd, log, ret );

	return ret;
}

/**
 * Attempt to add an item in guild storage, then refresh it
 * @param sd : player attempting to open the guild_storage
 * @param stor : guild_storage
 * @param item : item to add
 * @param amount : number of item to add
 * @return True : success, False : fail
 */
bool storage_guild_additem(map_session_data* sd, struct s_storage* stor, struct item* item_data, int32 amount)
{
	struct item_data *id;
	int32 i;

	nullpo_ret(sd);
	nullpo_ret(stor);
	nullpo_ret(item_data);

	if(item_data->nameid == 0 || amount <= 0)
		return false;

	id = itemdb_search(item_data->nameid);

	if( id->stack.guild_storage && amount > id->stack.amount ) // item stack limitation
		return false;

	if (!itemdb_canguildstore(item_data, pc_get_group_level(sd)) || item_data->expire_time) { // Check if item is storable. [Skotlex]
		clif_displaymessage (sd->fd, msg_txt(sd,264));
		return false;
	}

	if ((item_data->bound == BOUND_ACCOUNT || item_data->bound > BOUND_GUILD) && !pc_can_give_bounded_items(sd)) {
		clif_displaymessage(sd->fd, msg_txt(sd,294));
		return false;
	}

	if(itemdb_isstackable2(id)) { //Stackable
		for(i = 0; i < stor->max_amount; i++) {
			if(compare_item(&stor->u.items_guild[i], item_data)) {
				if( amount > MAX_AMOUNT - stor->u.items_guild[i].amount || ( id->stack.guild_storage && amount > id->stack.amount - stor->u.items_guild[i].amount ) )
					return false;

				stor->u.items_guild[i].amount += amount;
				clif_storageitemadded(sd,&stor->u.items_guild[i],i,amount);
				stor->dirty = true;

				storage_guild_log( sd, &stor->u.items_guild[i], amount );

				return true;
			}
		}
	}

	//Add item
	for(i = 0; i < stor->max_amount && stor->u.items_guild[i].nameid; i++);
	if(i >= stor->max_amount)
		return false;

	memcpy(&stor->u.items_guild[i],item_data,sizeof(stor->u.items_guild[0]));
	stor->u.items_guild[i].amount = amount;
	stor->amount++;
	clif_storageitemadded(sd,&stor->u.items_guild[i],i,amount);
	clif_updatestorageamount(*sd, stor->amount, stor->max_amount);
	stor->dirty = true;

	storage_guild_log( sd, &stor->u.items_guild[i], amount );

	return true;
}

/**
 * Attempt to add an item in guild storage, then refresh i
 * @param stor : guild_storage
 * @param item : item to add
 * @param amount : number of item to add
 * @return True : success, False : fail
 */
bool storage_guild_additem2(struct s_storage* stor, struct item* item, int32 amount) {
	int32 i;

	nullpo_ret(stor);
	nullpo_ret(item);

	if (item->nameid == 0 || amount <= 0)
		return false;

	std::shared_ptr<item_data> id = item_db.find(item->nameid);

	if (id == nullptr || item->expire_time)
		return false;

	if (itemdb_isstackable2(id.get())) { // Stackable
		for (i = 0; i < stor->max_amount; i++) {
			if (compare_item(&stor->u.items_guild[i], item)) {
				// Set the amount, make it fit with max amount
				amount = min(amount, ((id->stack.guild_storage) ? id->stack.amount : MAX_AMOUNT) - stor->u.items_guild[i].amount);
				if (amount != item->amount)
					ShowWarning("storage_guild_additem2: Stack limit reached! Altered amount of item \"" CL_WHITE "%s" CL_RESET "\" (%u). '" CL_WHITE "%d" CL_RESET "' -> '" CL_WHITE"%d" CL_RESET "'.\n", id->name.c_str(), id->nameid, item->amount, amount);
				stor->u.items_guild[i].amount += amount;
				stor->dirty = true;
				return true;
			}
		}
	}

	// Add the item
	for (i = 0; i < stor->max_amount && stor->u.items_guild[i].nameid; i++);
	if (i >= stor->max_amount)
		return false;

	memcpy(&stor->u.items_guild[i], item, sizeof(stor->u.items_guild[0]));
	stor->u.items_guild[i].amount = amount;
	stor->amount++;
	stor->dirty = true;
	return true;
}

/**
 * Attempt to delete an item in guild storage, then refresh it
 * @param sd : player
 * @param stor : guild_storage
 * @param n : index of item in guild storage
 * @param amount : number of item to delete
 * @return True : success, False : fail
 */
bool storage_guild_delitem(map_session_data* sd, struct s_storage* stor, int32 n, int32 amount)
{
	nullpo_retr(1, sd);
	nullpo_retr(1, stor);

	if(!stor->u.items_guild[n].nameid || stor->u.items_guild[n].amount < amount)
		return false;

	// Log before removing it
	storage_guild_log( sd, &stor->u.items_guild[n], -amount );

	stor->u.items_guild[n].amount -= amount;

	if(!stor->u.items_guild[n].amount) {
		memset(&stor->u.items_guild[n],0,sizeof(stor->u.items_guild[0]));
		stor->amount--;
		clif_updatestorageamount(*sd, stor->amount, stor->max_amount);
	}

	clif_storageitemremoved( *sd, n, amount );
	stor->dirty = true;
	return true;
}

/**
 * Attempt to add an item in guild storage from inventory, then refresh it
 * @param sd : player
 * @param amount : number of item to delete
 */
void storage_guild_storageadd(map_session_data* sd, int32 index, int32 amount)
{
	struct s_storage *stor;

	nullpo_retv(sd);
	nullpo_retv(stor = guild2storage2(sd->status.guild_id));

	if( !stor->status || stor->amount > stor->max_amount )
		return;

	if( index < 0 || index >= MAX_INVENTORY )
		return;

	if( sd->inventory.u.items_inventory[index].nameid == 0 )
		return;

	if( amount < 1 || amount > sd->inventory.u.items_inventory[index].amount )
		return;

	if (itemdb_ishatched_egg(&sd->inventory.u.items_inventory[index]))
		return;

	if( stor->lock ) {
		storage_guild_storageclose(sd);
		return;
	}

	if(storage_guild_additem(sd,stor,&sd->inventory.u.items_inventory[index],amount))
		pc_delitem(sd,index,amount,0,4,LOG_TYPE_GSTORAGE);
	else {
		clif_storageitemremoved( *sd, index, 0 );
		clif_dropitem( *sd, index, 0 );
	}
}

/**
 * Attempt to retrieve an item from guild storage to inventory, then refresh it
 * @param sd : player
 * @param index : index of item in storage
 * @param amount : number of item to get
 * @return 1:success, 0:fail
 */
void storage_guild_storageget(map_session_data* sd, int32 index, int32 amount, bool favorite)
{
	struct s_storage *stor;
	unsigned char flag = 0;

	nullpo_retv(sd);
	nullpo_retv(stor = guild2storage2(sd->status.guild_id));

	if(!stor->status)
		return;

	if(index < 0 || index >= stor->max_amount)
		return;

	if(stor->u.items_guild[index].nameid == 0)
		return;

	if(amount < 1 || amount > stor->u.items_guild[index].amount)
		return;

	if( stor->lock ) {
		storage_guild_storageclose(sd);
		return;
	}

	if((flag = pc_additem(sd,&stor->u.items_guild[index],amount,LOG_TYPE_GSTORAGE,favorite)) == 0)
		storage_guild_delitem(sd,stor,index,amount);
	else { // inform fail
		clif_storageitemremoved( *sd, index, 0 );
		clif_additem(sd,0,0,flag);
	}
}

/**
 * Attempt to add an item in guild storage from cart, then refresh it
 * @param sd : player
 * @param index : index of item in cart
 * @param amount : number of item to transfer
 */
void storage_guild_storageaddfromcart(map_session_data* sd, int32 index, int32 amount)
{
	struct s_storage *stor;

	nullpo_retv(sd);
	nullpo_retv(stor = guild2storage2(sd->status.guild_id));

	if( !stor->status || stor->amount > stor->max_amount )
		return;

	if( index < 0 || index >= MAX_CART )
		return;

	if( sd->cart.u.items_cart[index].nameid == 0 )
		return;

	if( amount < 1 || amount > sd->cart.u.items_cart[index].amount )
		return;

	if(storage_guild_additem(sd,stor,&sd->cart.u.items_cart[index],amount))
		pc_cart_delitem(sd,index,amount,0,LOG_TYPE_GSTORAGE);
	else {
		clif_storageitemremoved( *sd, index, 0 );
		clif_dropitem( *sd, index, 0 );
	}
}

/**
 * Attempt to retrieve an item from guild storage to cart, then refresh it
 * @param sd : player
 * @param index : index of item in storage
 * @param amount : number of item to transfer
 * @return 1:fail, 0:success
 */
void storage_guild_storagegettocart(map_session_data* sd, int32 index, int32 amount)
{
	int16 flag;
	struct s_storage *stor;

	nullpo_retv(sd);
	nullpo_retv(stor = guild2storage2(sd->status.guild_id));

	if(!stor->status)
		return;

	if(index < 0 || index >= stor->max_amount)
		return;

	if(stor->u.items_guild[index].nameid == 0)
		return;

	if(amount < 1 || amount > stor->u.items_guild[index].amount)
		return;

	if((flag = pc_cart_additem(sd,&stor->u.items_guild[index],amount,LOG_TYPE_GSTORAGE)) == 0)
		storage_guild_delitem(sd,stor,index,amount);
	else {
		clif_storageitemremoved( *sd, index, 0 );
		if (flag == ADDITEM_INVALID)
			clif_cart_additem_ack( *sd, ADDITEM_TO_CART_FAIL_WEIGHT );
		else
			clif_cart_additem_ack( *sd, ADDITEM_TO_CART_FAIL_COUNT );
	}
}

/**
 * Request to save guild storage
 * @param account_id : account requesting the save
 * @param guild_id : guild to take the guild_storage
 * @param flag : 1=char quitting, close the storage
 * @return False : fail (no storage), True : success (requested)
 */
bool storage_guild_storagesave(uint32 account_id, int32 guild_id, int32 flag)
{
	struct s_storage *stor = guild2storage2(guild_id);

	if (stor) {
		if (flag&CSAVE_QUIT) //Char quitting, close it.
			stor->status = false;

		if (stor->dirty)
			intif_send_guild_storage(account_id,stor);

		return true;
	}

	return false;
}

/**
 * ACK save of guild storage
 * @param guild_id : guild to use the storage
 */
void storage_guild_storagesaved(int32 guild_id)
{
	struct s_storage *stor;

	if ((stor = guild2storage2(guild_id)) != nullptr) {
		if (stor->dirty && !stor->status) // Storage has been correctly saved.
			stor->dirty = false;
	}
}

/**
 * Close storage for player then save it
 * @param sd : player
 */
void storage_guild_storageclose(map_session_data* sd)
{
	struct s_storage *stor;

	nullpo_retv(sd);
	nullpo_retv(stor = guild2storage2(sd->status.guild_id));

	clif_storageclose( *sd );
	if (stor->status) {
		if (save_settings&CHARSAVE_STORAGE)
			chrif_save(sd, CSAVE_INVENTORY|CSAVE_CART); //This one also saves the storage. [Skotlex]
		else
			storage_guild_storagesave(sd->status.account_id, sd->status.guild_id,0);

		stor->status = false;
	}

	sd->state.storage_flag = 0;
}

/**
 * Close storage for player then save it
 * @param sd
 * @param flag
 */
void storage_guild_storage_quit(map_session_data* sd, int32 flag)
{
	struct s_storage *stor;

	nullpo_retv(sd);
	nullpo_retv(stor = guild2storage2(sd->status.guild_id));

	if (flag) {	//Only during a guild break flag is 1 (don't save storage)
		clif_storageclose( *sd );

		if (save_settings&CHARSAVE_STORAGE)
			chrif_save(sd, CSAVE_INVENTORY|CSAVE_CART);

		sd->state.storage_flag = 0;
		stor->status = false;
		return;
	}

	if (stor->status) {
		if (save_settings&CHARSAVE_STORAGE)
			chrif_save(sd, CSAVE_INVENTORY|CSAVE_CART);
		else
			storage_guild_storagesave(sd->status.account_id,sd->status.guild_id,1);
	}

	sd->state.storage_flag = 0;
	stor->status = false;
}

/**
 * Open premium storage
 * @param sd Player
 **/
void storage_premiumStorage_open(map_session_data *sd) {
	nullpo_retv(sd);

	sd->state.storage_flag = 3;
	storage_sortitem(sd->premiumStorage);
	clif_storagelist(sd, sd->premiumStorage.items, ARRAYLENGTH(sd->premiumStorage.items), storage_getName(sd->premiumStorage.stor_id));
	clif_updatestorageamount(*sd, sd->premiumStorage.amount, sd->premiumStorage.max_amount);
	clif_moonclient_storage_prices(sd, sd->premiumStorage.items, ARRAYLENGTH(sd->premiumStorage.items), true);
	// [Stingor] Onglets du viewer (cf. storage_storageopen) : c'est ce
	// paquet qui dit au client SUR QUEL storage il vient d'atterrir — le nom seul
	// ne suffit pas à identifier l'onglet actif.
	clif_moonclient_storage_list(sd, sd->premiumStorage.stor_id);

	// [Stingor] @storeall N / @storecard: the premium storage may only become truly available here
	// (loaded asynchronously from the char-server), so the deferred item transfer runs at this point,
	// never right after storage_premiumStorage_load(), to avoid racing the async load.
	// pending_storeall dit qu'un rangement est arme ; pending_storeall_cards_only dit lequel.
	if (sd->state.pending_storeall) {
		bool cards_only = sd->state.pending_storeall_cards_only;

		sd->state.pending_storeall = false;
		sd->state.pending_storeall_cards_only = false;

		if (cards_only)
			storage_premiumStorage_storecards(sd);
		else
			storage_premiumStorage_storeall(sd);
	}
}

// [Stingor] Au-delà, une demande de storage alternatif restée sans réponse (perte
// du char-server) est tenue pour perdue : l'ouverture redevient possible. Sans
// danger, intif_parse_StorageReceived sauvant d'abord un storage modifié qu'une
// réponse tardive remplacerait.
static const t_tick PREMIUM_STORAGE_REQUEST_TIMEOUT = 10000;

/**
 * [Stingor] Vrai tant qu'un storage alternatif demandé au char-server n'est pas
 * arrivé.
 * @param sd Player
 **/
bool storage_premiumStorage_loading(map_session_data *sd) {
	nullpo_retr(false, sd);

	if (sd->premium_storage_pending_id == 0)
		return false;
	if (DIFF_TICK(gettick(), sd->premium_storage_request_tick) >= PREMIUM_STORAGE_REQUEST_TIMEOUT) {
		sd->premium_storage_pending_id = 0;
		// [Stingor] La réponse est tenue pour perdue : le rangement qui l'attendait
		// aussi, sinon il partirait à la prochaine ouverture manuelle.
		sd->state.pending_storeall = false;
		sd->state.pending_storeall_cards_only = false;
		return false;
	}
	return true;
}

/**
 * Request to open premium storage
 * @param sd Player who request
 * @param num Storage number
 * @param mode Storage mode @see enum e_storage_mode
 * @return 1:Success to request, 0:Failed
 * @author [Cydh]
 **/
bool storage_premiumStorage_load(map_session_data *sd, uint8 num, uint8 mode) {
	nullpo_ret(sd);

	if (sd->state.storage_flag)
		return 0;

	if (pc_istrading2(sd)) // [Stingor]
		return 0;

	if (!pc_can_give_items(sd)) { // check is this GM level is allowed to put items to storage
		clif_displaymessage( sd->fd, msg_txt( sd, 246 ) ); // Your GM level doesn't authorize you to perform this action.
		return 0;
	}

	// [Stingor] -->
	// Un chargement en vol interdit toute ouverture, y compris depuis la copie
	// en mémoire : la réponse attendue la remplacera.
	if (storage_premiumStorage_loading(sd))
		return 0;

	if (sd->premiumStorage.stor_id != num) {
		if (!intif_storage_request(sd, TABLE_STORAGE, num, mode))
			return 0;
		sd->premium_storage_pending_id = num;
		sd->premium_storage_request_tick = gettick();
		return 1;
	} else {
		sd->premiumStorage.state.put = (mode&STOR_MODE_PUT) ? 1 : 0;
		sd->premiumStorage.state.get = (mode&STOR_MODE_GET) ? 1 : 0;
		storage_premiumStorage_open(sd);
		return 1;
	}

	ShowWarning("Premium storage (%d) introuvable\n", sd->premiumStorage.stor_id);
	// [Stingor] <--

	return 0;
}

/**
 * Request to save premium storage
 * @param sd Player who has the storage
 * @author [Cydh]
 **/
void storage_premiumStorage_save(map_session_data *sd) {
	nullpo_retv(sd);

	intif_storage_save(sd, &sd->premiumStorage);
}

/**
 * Request to close premium storage
 * @param sd Player who has the storage
 * @author [Cydh]
 **/
void storage_premiumStorage_close(map_session_data *sd) {
	nullpo_retv(sd);

	if (sd->premiumStorage.dirty) {
		if (save_settings&CHARSAVE_STORAGE)
			chrif_save(sd, CSAVE_INVENTORY|CSAVE_CART);
		else
			storage_premiumStorage_save(sd);	
	}

	if( sd->state.storage_flag == 3 ){
		sd->state.storage_flag = 0;
		clif_storageclose( *sd );
	}
}

/**
 * Move all unequipped, non-favorite inventory items into the premium storage
 * that is currently loaded for this player, then close it.
 * Must only run once the requested premium storage is actually loaded (i.e.
 * from storage_premiumStorage_open()), since storage_premiumStorage_load()
 * may only have fired an async request to the char-server when switching to
 * a storage number that wasn't already cached in sd->premiumStorage.
 * @param sd Player
 * @author [Stingor]
 **/
void storage_premiumStorage_storeall(map_session_data *sd) {
	char output[128];
	uint8 num;

	nullpo_retv(sd);

	num = sd->premiumStorage.stor_id;

	for (int32 i = 0; i < MAX_INVENTORY; i++) {
		if (sd->inventory.u.items_inventory[i].amount) {
			// [Stingor] Le sac de quête ne se range pas : ses objets sont sautés, sans
			// un refus écrit par pile.
			if (pc_item_is_quest(sd->inventory_data[i]))
				continue;
			if (sd->inventory.u.items_inventory[i].equip == 0 && !sd->inventory.u.items_inventory[i].favorite)
				storage_storageadd(sd, &sd->premiumStorage, i, sd->inventory.u.items_inventory[i].amount);
		}
	}

	storage_premiumStorage_close(sd);

	sprintf(output, msg_txt(sd,1852), num); // Tous les objets sont stockés dans le storage alternatif %d.
	clif_displaymessage(sd->fd, output);
}

/**
 * Store every card of the inventory into the premium storage that is currently loaded.
 * Deferred half of @storecard: only ever called from storage_premiumStorage_open(), i.e.
 * once the storage is REALLY loaded — see the comment there.
 * @param sd Player who has the storage
 * @author [Stingor]
 **/
void storage_premiumStorage_storecards(map_session_data *sd) {
	nullpo_retv(sd);

	// Le filtre est celui de la commande d'origine : la quantite et le type, rien d'autre.
	// Contrairement a storeall(), les cartes « favorites » ne sont PAS epargnees — comportement
	// historique, conserve tel quel pour ne pas changer ce que les joueurs ont pris l'habitude.
	for (int32 i = 0; i < MAX_INVENTORY; i++) {
		if (sd->inventory.u.items_inventory[i].amount
			&& itemdb_type(sd->inventory.u.items_inventory[i].nameid) == IT_CARD)
			storage_storageadd(sd, &sd->premiumStorage, i, sd->inventory.u.items_inventory[i].amount);
	}

	storage_premiumStorage_close(sd);

	clif_displaymessage(sd->fd, msg_txt(sd,1851)); // Toutes les Cards sont stockées dans le storage alternatif 5.
}

/**
 * Force save the premium storage
 * @param sd Player who has the storage
 * @author [Cydh]
 **/
void storage_premiumStorage_quit(map_session_data *sd) {
	nullpo_retv(sd);

	if (save_settings&CHARSAVE_STORAGE)
		chrif_save(sd, CSAVE_INVENTORY|CSAVE_CART);
	else
		storage_premiumStorage_save(sd);
}
