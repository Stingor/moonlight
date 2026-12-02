// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

// [Stingor] Lot 2 de docs/plan-storage-etendu.md : le coffre de compte voyage
// entre map-server et char-server par ENTRÉES, plus en structure brute.
//
// Seules les cases occupées partent, en `(index, item)`, et chaque trame porte
// des entrées entières. Le récepteur assemble et n'applique qu'à la fin, après
// avoir vérifié le compte, les index et l'absence de doublon : un assemblage
// partiel ne touche ni la mémoire ni la base.
//
// Une seule mise en page pour les deux sens :
//   0x388d char → map, chargement (char_id = 0)
//   0x308c map → char, sauvegarde
//
//   <cmd>.W <len>.W <account_id>.L <char_id>.L <transfer_id>.L <result>.B
//   <last>.B <total>.L <offset>.L <header>.?B <count>.W <format>.B
//   { <index>.W <partition>.B <item>.?B }*count
//
// [Stingor] `format` (FORMAT) : la mise en page des entrées. Une trame d'un autre
// format est refusée, VIDE COMPRISE : sans lui, un coffre vide passait entre un
// char et un map de versions différentes (même longueur à count = 0), puis
// chaque sauvegarde non vide était refusée et les dépôts se perdaient (R5).
//
// [Stingor] Lot 5 bis : `partition` est celle de la case (s_account_storage::
// partition), 0 = non classé. Elle voyage avec la case, dans les deux sens.
//
// `total` : nombre d'entrées du transfert ; `offset` : nombre d'entrées déjà
// envoyées avant cette trame ; `last` : dernière trame. Un transfert sans case
// occupée tient en une trame à count = 0 (succès ou échec de chargement).

#ifndef STORAGE_ENTRIES_HPP
#define STORAGE_ENTRIES_HPP

#include <cstring>
#include <memory>
#include <unordered_map>
#include <vector>

#include "cbasetypes.hpp"
#include "mmo.hpp"
#include "showmsg.hpp"
#include "socket.hpp"
#include "timer.hpp"

namespace storage_entries {

constexpr size_t OFS_AID = 4;
constexpr size_t OFS_CID = 8;
constexpr size_t OFS_TRANSFER = 12;
constexpr size_t OFS_RESULT = 16;
constexpr size_t OFS_LAST = 17;
constexpr size_t OFS_TOTAL = 18;
constexpr size_t OFS_OFFSET = 22;
constexpr size_t OFS_HEADER = 26;
constexpr size_t OFS_COUNT = OFS_HEADER + sizeof( s_storage_header );
constexpr size_t OFS_FORMAT = OFS_COUNT + 2;
constexpr size_t HEAD_SIZE = OFS_FORMAT + 1;
/// 2 : lot 5 bis, la partition dans l'entrée. À changer avec la mise en page.
constexpr uint8 FORMAT = 2;
constexpr size_t OFS_ENTRY_PARTITION = 2;
constexpr size_t OFS_ENTRY_ITEM = 3;
constexpr size_t ENTRY_SIZE = OFS_ENTRY_ITEM + sizeof( struct item );
constexpr size_t PER_PACKET = ( UINT16_MAX - HEAD_SIZE ) / ENTRY_SIZE;

/// Nombre de cases que peut désigner un index reçu.
constexpr size_t CAPACITY = ARRAYLENGTH( s_account_storage{}.items );

static_assert( PER_PACKET > 0, "a storage entry does not fit in an inter-server packet" );
static_assert( CAPACITY <= UINT16_MAX, "storage entry index is sent as a uint16" );

/// Envoie le coffre `stor` en trames `cmd` sur `fd`. Seules les cases à
/// nameid non nul partent.
inline void send( int32 fd, uint16 cmd, uint32 account_id, uint32 char_id, uint32 transfer_id, bool result, const s_account_storage& stor ){
	std::vector<uint16> used;

	used.reserve( CAPACITY );
	for( size_t i = 0; i < CAPACITY; ++i ){
		if( stor.items[i].nameid != 0 )
			used.push_back( static_cast<uint16>( i ) );
	}

	const uint32 total = static_cast<uint32>( used.size() );
	uint32 offset = 0;

	do{
		const uint32 count = ( total - offset > PER_PACKET ) ? static_cast<uint32>( PER_PACKET ) : total - offset;
		const size_t len = HEAD_SIZE + count * ENTRY_SIZE;
		const bool last = ( offset + count == total );

		WFIFOHEAD( fd, len );
		WFIFOW( fd, 0 ) = cmd;
		WFIFOW( fd, 2 ) = static_cast<uint16>( len );
		WFIFOL( fd, OFS_AID ) = account_id;
		WFIFOL( fd, OFS_CID ) = char_id;
		WFIFOL( fd, OFS_TRANSFER ) = transfer_id;
		WFIFOB( fd, OFS_RESULT ) = result ? 1 : 0;
		WFIFOB( fd, OFS_LAST ) = last ? 1 : 0;
		WFIFOL( fd, OFS_TOTAL ) = total;
		WFIFOL( fd, OFS_OFFSET ) = offset;
		memcpy( WFIFOP( fd, OFS_HEADER ), static_cast<const s_storage_header*>( &stor ), sizeof( s_storage_header ) );
		WFIFOW( fd, OFS_COUNT ) = static_cast<uint16>( count );
		WFIFOB( fd, OFS_FORMAT ) = FORMAT;

		for( uint32 k = 0; k < count; ++k ){
			const uint16 index = used[offset + k];
			const size_t pos = HEAD_SIZE + k * ENTRY_SIZE;

			WFIFOW( fd, pos ) = index;
			WFIFOB( fd, pos + OFS_ENTRY_PARTITION ) = stor.partition[index];
			memcpy( WFIFOP( fd, pos + OFS_ENTRY_ITEM ), &stor.items[index], sizeof( struct item ) );
		}

		WFIFOSET( fd, len );
		offset += count;
	}while( offset < total );
}

/// Un transfert en cours d'assemblage.
struct s_assembly {
	int32 fd = -1; ///< session d'où viennent les trames
	uint32 transfer_id = 0;
	uint32 char_id = 0;
	uint32 total = 0;
	uint32 received = 0;
	bool result = false;
	t_tick started = 0;
	std::unique_ptr<s_account_storage> stor;
	std::vector<bool> seen;
};

/// Transfert reconstitué, prêt à être appliqué.
struct s_complete {
	uint32 account_id = 0;
	uint32 char_id = 0;
	uint32 transfer_id = 0; ///< [Stingor] renvoyé dans l'accusé de sauvegarde (0x388b)
	bool result = false;
	std::unique_ptr<s_account_storage> stor;
};

enum e_feed {
	FEED_PENDING, ///< trame acceptée, d'autres suivent
	FEED_DONE, ///< transfert complet, dans `out`
	FEED_ERROR, ///< trame refusée ; tout assemblage de ce compte est jeté
};

/// Assemblages en cours, par (session, compte). Les trames d'un transfert se
/// suivent sur un seul flux TCP : une session n'en a jamais deux en même temps
/// pour un compte. Deux map-servers peuvent en revanche sauver le même compte
/// à la suite (changement de map-server) : chacun garde son assemblage (R2).
class c_assembler {
	std::unordered_map<uint64, s_assembly> pending;
	const char* name;

	static uint64 key_of( int32 fd, uint32 account_id ){
		return ( static_cast<uint64>( static_cast<uint32>( fd ) ) << 32 ) | account_id;
	}

	static uint32 account_of( uint64 key ){
		return static_cast<uint32>( key & 0xFFFFFFFFu );
	}

public:
	explicit c_assembler( const char* name ) : name( name ) {}

	/// Lit la trame en tête de `fd`, longueur `len` déjà vérifiée par l'appelant.
	e_feed feed( int32 fd, size_t len, s_complete& out ){
		if( len < HEAD_SIZE ){
			ShowError( "%s: storage entries packet too short (%" PRIuPTR ").\n", name, len );
			return FEED_ERROR;
		}

		const uint32 account_id = RFIFOL( fd, OFS_AID );
		const uint32 char_id = RFIFOL( fd, OFS_CID );
		const uint32 transfer_id = RFIFOL( fd, OFS_TRANSFER );
		const bool result = RFIFOB( fd, OFS_RESULT ) != 0;
		const bool last = RFIFOB( fd, OFS_LAST ) != 0;
		const uint32 total = RFIFOL( fd, OFS_TOTAL );
		const uint32 offset = RFIFOL( fd, OFS_OFFSET );
		const uint32 count = RFIFOW( fd, OFS_COUNT );

		if( len != HEAD_SIZE + count * ENTRY_SIZE || total > CAPACITY || RFIFOB( fd, OFS_FORMAT ) != FORMAT ){
			ShowError( "%s: malformed storage entries packet (AID: %u, len %" PRIuPTR ", count %u, total %u). Rebuild map-server and char-server together.\n", name, account_id, len, count, total );
			pending.erase( key_of( fd, account_id ) );
			return FEED_ERROR;
		}

		const uint64 key = key_of( fd, account_id );
		auto it = pending.find( key );

		if( offset == 0 ){
			if( it != pending.end() ){
				// Ne peut pas arriver sur un seul flux : un défaut. Ni l'ancien
				// transfert ni le nouveau ne sont appliqués, jamais un mélange.
				ShowError( "%s: storage transfer %u started while transfer %u was incomplete (AID: %u). Both are discarded.\n", name, transfer_id, it->second.transfer_id, account_id );
				pending.erase( it );
				return FEED_ERROR;
			}

			s_assembly a;

			a.fd = fd;
			a.transfer_id = transfer_id;
			a.char_id = char_id;
			a.total = total;
			a.result = result;
			a.started = gettick();
			a.stor = std::make_unique<s_account_storage>();
			a.seen.assign( CAPACITY, false );
			memcpy( static_cast<s_storage_header*>( a.stor.get() ), RFIFOP( fd, OFS_HEADER ), sizeof( s_storage_header ) );
			it = pending.emplace( key, std::move( a ) ).first;
		}else if( it == pending.end() || it->second.transfer_id != transfer_id || it->second.fd != fd
			|| it->second.received != offset || it->second.total != total ){
			ShowError( "%s: storage entries packet out of sequence (AID: %u, transfer %u, offset %u). Transfer discarded.\n", name, account_id, transfer_id, offset );
			pending.erase( key );
			return FEED_ERROR;
		}

		s_assembly& a = it->second;

		if( a.received + count > a.total ){
			ShowError( "%s: storage transfer %u carries more entries than announced (%u) (AID: %u). Transfer discarded.\n", name, transfer_id, a.total, account_id );
			pending.erase( it );
			return FEED_ERROR;
		}

		for( uint32 k = 0; k < count; ++k ){
			const size_t pos = HEAD_SIZE + k * ENTRY_SIZE;
			const uint16 index = RFIFOW( fd, pos );

			if( index >= CAPACITY || a.seen[index] ){
				ShowError( "%s: storage transfer %u has an invalid or duplicated index %u (AID: %u). Transfer discarded.\n", name, transfer_id, index, account_id );
				pending.erase( it );
				return FEED_ERROR;
			}
			a.seen[index] = true;
			a.stor->partition[index] = RFIFOB( fd, pos + OFS_ENTRY_PARTITION );
			memcpy( &a.stor->items[index], RFIFOP( fd, pos + OFS_ENTRY_ITEM ), sizeof( struct item ) );
		}
		a.received += count;

		if( !last ){
			if( a.received >= a.total ){
				ShowError( "%s: storage transfer %u not closed after its %u entries (AID: %u). Transfer discarded.\n", name, transfer_id, a.total, account_id );
				pending.erase( it );
				return FEED_ERROR;
			}
			return FEED_PENDING;
		}

		if( a.received != a.total ){
			ShowError( "%s: storage transfer %u closed with %u entries out of %u (AID: %u). Transfer discarded.\n", name, transfer_id, a.received, a.total, account_id );
			pending.erase( it );
			return FEED_ERROR;
		}

		out.account_id = account_id;
		out.char_id = a.char_id;
		out.transfer_id = a.transfer_id;
		out.result = a.result;
		out.stor = std::move( a.stor );
		pending.erase( it );
		return FEED_DONE;
	}

	/// Jette les assemblages d'un compte, quelle que soit la session (sortie du joueur).
	void drop( uint32 account_id ){
		for( auto it = pending.begin(); it != pending.end(); ){
			if( account_of( it->first ) == account_id )
				it = pending.erase( it );
			else
				++it;
		}
	}

	/// Jette les assemblages venus d'une session (déconnexion). Un fd négatif
	/// (emplacement de map-server vide) ne désigne rien.
	void drop_fd( int32 fd ){
		if( fd < 0 )
			return;
		for( auto it = pending.begin(); it != pending.end(); ){
			if( it->second.fd == fd )
				it = pending.erase( it );
			else
				++it;
		}
	}

	/// Jette tous les assemblages (perte du char-server).
	void drop_all(){
		pending.clear();
	}

	/// Jette les assemblages plus vieux que `timeout` ms.
	void expire( t_tick timeout ){
		const t_tick now = gettick();

		for( auto it = pending.begin(); it != pending.end(); ){
			if( DIFF_TICK( now, it->second.started ) > timeout ){
				ShowWarning( "%s: storage transfer %u timed out (AID: %u, %u/%u entries). Discarded.\n", name, it->second.transfer_id, account_of( it->first ), it->second.received, it->second.total );
				it = pending.erase( it );
			}else
				++it;
		}
	}
};

/// Délai au-delà duquel un assemblage est jeté.
constexpr t_tick TIMEOUT = 60 * 1000;

} // namespace storage_entries

#endif /* STORAGE_ENTRIES_HPP */
