// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

// [Stingor] Appariement des lignes SQL d'un contenant avec ses cases en
// mémoire, en temps linéaire (lot 3 de docs/plan-storage-etendu.md).
//
// L'ancienne boucle de char_memitemdata_to_sql cherchait, pour chaque ligne
// lue en base, la PREMIÈRE case non vide, pas encore appariée, de même clé
// (nameid, card[0..3], unique_id) : N lignes × N cases comparaisons. Ici, les
// cases sont rangées par clé, dans l'ordre du tableau, et chaque clé garde un
// curseur sur sa prochaine case libre. Une case n'est appariée que par ce
// curseur : le résultat est exactement celui de l'ancienne boucle.
//
// ⚠ Ne pas apparier par item.id : un objet venu d'un autre contenant porte
// l'id d'une ligne d'une AUTRE table.
//
// [Stingor] Lot 5 bis, R5 : la PARTITION de la case n'entre PAS dans la clé.
// L'UPDATE réécrit `partition_id` sur la ligne appariée : un rangement est une
// mise à jour en place. Dans la clé, il devenait un DELETE puis un INSERT, sans
// transaction : un arrêt entre les deux perdait ou doublait la pile.
//
// En-tête sans dépendance au reste du serveur : tools/storage_match_test.cpp
// l'inclut pour comparer les deux algorithmes sur un corpus aléatoire.

#ifndef CHAR_ITEMMATCH_HPP
#define CHAR_ITEMMATCH_HPP

#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace itemmatch {

struct s_key {
	uint32_t nameid;
	uint32_t card[4];
	uint64_t unique_id;

	bool operator==( const s_key& o ) const {
		return nameid == o.nameid
			&& card[0] == o.card[0] && card[1] == o.card[1]
			&& card[2] == o.card[2] && card[3] == o.card[3]
			&& unique_id == o.unique_id;
	}
};

struct s_key_hash {
	size_t operator()( const s_key& k ) const {
		uint64_t h = 1469598103934665603ULL;
		auto mix = [&h]( uint64_t v ){
			h ^= v + 0x9e3779b97f4a7c15ULL + ( h << 6 ) + ( h >> 2 );
		};
		mix( k.nameid );
		mix( k.card[0] );
		mix( k.card[1] );
		mix( k.card[2] );
		mix( k.card[3] );
		mix( k.unique_id );
		return static_cast<size_t>( h );
	}
};

template <typename T>
s_key key_of( const T& it ){
	return s_key{ static_cast<uint32_t>( it.nameid ),
		{ static_cast<uint32_t>( it.card[0] ), static_cast<uint32_t>( it.card[1] ),
		  static_cast<uint32_t>( it.card[2] ), static_cast<uint32_t>( it.card[3] ) },
		static_cast<uint64_t>( it.unique_id ) };
}

/// Index des cases non vides d'un tableau, par clé.
class c_matcher {
	struct s_bucket {
		std::vector<int32_t> slots; ///< indices, dans l'ordre du tableau
		size_t next = 0; ///< première case pas encore appariée
	};

	std::unordered_map<s_key, s_bucket, s_key_hash> buckets;

public:
	template <typename T>
	c_matcher( const T items[], int32_t max ){
		buckets.reserve( max > 0 ? static_cast<size_t>( max ) : 0 );
		for( int32_t i = 0; i < max; ++i ){
			if( items[i].nameid == 0 )
				continue;
			buckets[key_of( items[i] )].slots.push_back( i );
		}
	}

	/// Case appariée à une ligne de base de cette clé, ou -1 : la ligne est à
	/// effacer. La case rendue ne sera plus rendue.
	template <typename T>
	int32_t take( const T& row ){
		auto it = buckets.find( key_of( row ) );

		if( it == buckets.end() || it->second.next >= it->second.slots.size() )
			return -1;

		return it->second.slots[it->second.next++];
	}
};

} // namespace itemmatch

#endif /* CHAR_ITEMMATCH_HPP */
