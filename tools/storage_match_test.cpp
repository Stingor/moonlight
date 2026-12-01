// [Stingor] Preuve d'équivalence du lot 3 (docs/plan-storage-etendu.md).
//
// Compare l'ancienne recherche quadratique de char_memitemdata_to_sql et le
// c_matcher de src/char/char_itemmatch.hpp sur un corpus aléatoire : doublons
// de même nameid et mêmes cartes, objets neufs à id = 0, objets retirés,
// quantités changées, cartes ou unique_id modifiés. Pour chaque cas, les deux
// versions produisent leurs requêtes (UPDATE / DELETE / INSERT, au même format
// que le serveur pour les champs de la clé et ceux qui décident de l'UPDATE),
// et les listes TRIÉES sont comparées texte contre texte.
//
// Construction (invite « x64 Native Tools ») :
//   cl /nologo /O2 /EHsc /std:c++17 /I ..\src\char storage_match_test.cpp
// Exécution : storage_match_test.exe [nombre_de_cas] [graine]

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>
#include <vector>

#include "char_itemmatch.hpp"

struct fake_item {
	int32_t id;
	uint32_t nameid;
	int32_t amount;
	uint32_t equip;
	char refine;
	uint32_t card[4];
	uint64_t unique_id;
};

static std::string update_of( const fake_item& mem, const fake_item& row ){
	char buf[256];
	snprintf( buf, sizeof( buf ), "UPDATE amount=%d equip=%u refine=%d WHERE id=%d",
		mem.amount, mem.equip, mem.refine, row.id );
	return buf;
}

static std::string delete_of( const fake_item& row ){
	char buf[64];
	snprintf( buf, sizeof( buf ), "DELETE id=%d", row.id );
	return buf;
}

static std::string insert_of( const fake_item& mem ){
	char buf[256];
	snprintf( buf, sizeof( buf ), "INSERT nameid=%u amount=%d equip=%u refine=%d card=%u,%u,%u,%u uid=%llu",
		mem.nameid, mem.amount, mem.equip, mem.refine,
		mem.card[0], mem.card[1], mem.card[2], mem.card[3],
		static_cast<unsigned long long>( mem.unique_id ) );
	return buf;
}

static bool same_fields( const fake_item& a, const fake_item& b ){
	return a.amount == b.amount && a.equip == b.equip && a.refine == b.refine;
}

/// Copie fidèle de l'ancienne boucle (char.cpp avant le lot 3).
static std::vector<std::string> run_old( const std::vector<fake_item>& items, const std::vector<fake_item>& rows ){
	std::vector<std::string> q;
	const int32_t max = static_cast<int32_t>( items.size() );
	std::vector<bool> flag( max, false );

	for( const fake_item& item : rows ){
		bool found = false;

		for( int32_t i = 0; i < max; ++i ){
			if( items[i].nameid == 0 || flag[i] )
				continue;
			if( items[i].nameid == item.nameid
			&&  items[i].card[0] == item.card[0]
			&&  items[i].card[1] == item.card[1]
			&&  items[i].card[2] == item.card[2]
			&&  items[i].card[3] == item.card[3]
			&&  items[i].unique_id == item.unique_id ){
				if( !same_fields( items[i], item ) )
					q.push_back( update_of( items[i], item ) );
				found = flag[i] = true;
				break;
			}
		}
		if( !found )
			q.push_back( delete_of( item ) );
	}
	for( int32_t i = 0; i < max; ++i )
		if( items[i].nameid != 0 && !flag[i] )
			q.push_back( insert_of( items[i] ) );
	return q;
}

/// La nouvelle version, telle que char.cpp l'emploie.
static std::vector<std::string> run_new( const std::vector<fake_item>& items, const std::vector<fake_item>& rows ){
	std::vector<std::string> q;
	const int32_t max = static_cast<int32_t>( items.size() );
	std::vector<bool> flag( max, false );
	itemmatch::c_matcher matcher( items.data(), max );

	for( const fake_item& item : rows ){
		const int32_t i = matcher.take( item );

		if( i >= 0 ){
			if( !same_fields( items[i], item ) )
				q.push_back( update_of( items[i], item ) );
			flag[i] = true;
		}else
			q.push_back( delete_of( item ) );
	}
	for( int32_t i = 0; i < max; ++i )
		if( items[i].nameid != 0 && !flag[i] )
			q.push_back( insert_of( items[i] ) );
	return q;
}

int main( int argc, char** argv ){
	const int cases = argc > 1 ? atoi( argv[1] ) : 20000;
	const uint32_t seed = argc > 2 ? static_cast<uint32_t>( strtoul( argv[2], nullptr, 10 ) ) : 20261201u;
	std::mt19937 rng( seed );
	auto r = [&rng]( int lo, int hi ){ return std::uniform_int_distribution<int>( lo, hi )( rng ); };
	long long total_queries = 0;

	for( int c = 0; c < cases; ++c ){
		// Peu de nameid distincts : beaucoup de doublons de même clé.
		const int max = r( 1, 3 ) == 1 ? r( 1, 20 ) : r( 50, 700 );
		const int nameids = r( 1, 12 );
		std::vector<fake_item> items( max );
		std::vector<fake_item> rows;
		int32_t next_id = 1;

		for( fake_item& it : items ){
			it = fake_item{};
			if( r( 0, 9 ) < 2 )
				continue; // case vide
			it.nameid = 500 + r( 0, nameids );
			it.amount = r( 1, 3 );
			it.refine = static_cast<char>( r( 0, 1 ) );
			if( r( 0, 4 ) == 0 )
				it.card[r( 0, 3 )] = 4000 + r( 0, 2 );
			if( r( 0, 9 ) == 0 )
				it.unique_id = static_cast<uint64_t>( r( 1, 3 ) );
		}

		// L'état « en base » : l'état en mémoire d'avant, dans un ordre de
		// lecture quelconque, puis modifié de part et d'autre.
		for( const fake_item& it : items ){
			if( it.nameid == 0 || r( 0, 9 ) == 0 )
				continue; // objet arrivé depuis : neuf, id = 0 en mémoire
			fake_item row = it;
			row.id = next_id++;
			if( r( 0, 6 ) == 0 )
				row.amount += r( 1, 5 ); // quantité changée
			if( r( 0, 15 ) == 0 )
				row.card[r( 0, 3 )] = 4100; // ligne qui n'a plus d'équivalent
			rows.push_back( row );
		}
		for( int k = r( 0, 5 ); k > 0; --k ){ // objets retirés depuis
			fake_item row{};
			row.id = next_id++;
			row.nameid = 500 + r( 0, nameids );
			row.amount = r( 1, 3 );
			rows.push_back( row );
		}
		if( r( 0, 30 ) == 0 ){ // ligne à nameid 0
			fake_item row{};
			row.id = next_id++;
			rows.push_back( row );
		}
		std::shuffle( rows.begin(), rows.end(), rng );
		for( fake_item& it : items ) // l'id en mémoire ne compte pas
			it.id = r( 0, 3 ) == 0 ? 0 : r( 1, 100000 );

		std::vector<std::string> qo = run_old( items, rows );
		std::vector<std::string> qn = run_new( items, rows );

		// Dans le même ordre d'abord (preuve plus forte que demandée), puis triées.
		if( qo != qn ){
			std::sort( qo.begin(), qo.end() );
			std::sort( qn.begin(), qn.end() );
			if( qo != qn ){
				printf( "ECHEC cas %d (graine %u) : %zu requetes contre %zu\n", c, seed, qo.size(), qn.size() );
				for( size_t i = 0; i < qo.size() || i < qn.size(); ++i ){
					const char* a = i < qo.size() ? qo[i].c_str() : "-";
					const char* b = i < qn.size() ? qn[i].c_str() : "-";
					if( i >= qo.size() || i >= qn.size() || qo[i] != qn[i] ){
						printf( "  ancien : %s\n  nouveau: %s\n", a, b );
						break;
					}
				}
				return 1;
			}
			printf( "cas %d : memes requetes, ordre different\n", c );
		}
		total_queries += static_cast<long long>( qo.size() );
	}
	printf( "OK : %d cas, %lld requetes identiques (graine %u)\n", cases, total_queries, seed );
	return 0;
}
