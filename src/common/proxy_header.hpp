// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#ifndef PROXY_HEADER_HPP
#define PROXY_HEADER_HPP

// [Stingor] L'en-tete PROXY protocol v2, qu'un relais TLS (HAProxy) ecrit en tete
// de connexion pour dire l'adresse reelle du joueur. Lecture seule d'octets : ni
// socket ni journal, pour servir au socket commun comme au serveur vocal, et se
// laisser eprouver sans serveur (tools/proxy_header_test.cpp).
//
//   0  signature   12 octets
//   12 version (4 bits hauts) et commande (4 bits bas)
//   13 famille (4 bits hauts) et transport (4 bits bas)
//   14 longueur de la suite, gros-boutiste
//   16 adresses, puis extensions ignorees

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace proxy_header {

constexpr size_t FIXED_SIZE = 16;
constexpr size_t SIGNATURE_SIZE = 12;
// Ce que le relais ajoute aux adresses tient en quelques dizaines d'octets :
// au-dela, ce n'est pas notre relais.
constexpr size_t MAX_BODY_SIZE = 512;

constexpr uint8_t SIGNATURE[SIGNATURE_SIZE] = { 0x0D, 0x0A, 0x0D, 0x0A, 0x00, 0x0D, 0x0A, 0x51, 0x55, 0x49, 0x54, 0x0A };

enum class e_result : uint8_t {
	ABSENT,     // ces octets ne sont pas un en-tete : une connexion directe
	INCOMPLETE, // un debut d'en-tete : attendre la suite
	INVALID,    // un en-tete qu'on ne sait pas lire : fermer
	LOCAL,      // le relais parle pour lui-meme (test de vie) : l'adresse reste la sienne
	ADDRESS,    // l'adresse du joueur est lue
};

struct s_parsed {
	e_result result = e_result::ABSENT;
	uint32_t source_ip = 0; // IPv4, ordre de la machine ; valable pour ADDRESS
	size_t size = 0;        // octets a retirer du flux ; valable pour LOCAL et ADDRESS
};

/// L'adresse vient-elle de cette machine (127.0.0.0/8) ? Seul un relais local est cru.
inline bool is_trusted_peer( uint32_t ip ){
	return ( ip >> 24 ) == 127;
}

inline s_parsed parse( const uint8_t* data, size_t size ){
	constexpr uint8_t VERSION_2 = 0x2;
	constexpr uint8_t COMMAND_LOCAL = 0x0;
	constexpr uint8_t COMMAND_PROXY = 0x1;
	constexpr uint8_t TCP_OVER_IPV4 = 0x11;
	constexpr size_t IPV4_BODY_SIZE = 12;

	s_parsed parsed;

	const size_t compared = size < SIGNATURE_SIZE ? size : SIGNATURE_SIZE;
	if( std::memcmp( data, SIGNATURE, compared ) != 0 ){
		return parsed;
	}
	if( size < FIXED_SIZE ){
		parsed.result = e_result::INCOMPLETE;
		return parsed;
	}

	parsed.result = e_result::INVALID;

	const size_t body = ( static_cast<size_t>( data[14] ) << 8 ) | data[15];
	if( ( data[12] >> 4 ) != VERSION_2 || body > MAX_BODY_SIZE ){
		return parsed;
	}
	const uint8_t command = data[12] & 0x0F;
	if( command != COMMAND_LOCAL && command != COMMAND_PROXY ){
		return parsed;
	}
	// Le serveur ne connait que l'IPv4 : une autre famille n'a pas d'adresse a donner.
	if( command == COMMAND_PROXY && ( data[13] != TCP_OVER_IPV4 || body < IPV4_BODY_SIZE ) ){
		return parsed;
	}
	if( size < FIXED_SIZE + body ){
		parsed.result = e_result::INCOMPLETE;
		return parsed;
	}

	parsed.size = FIXED_SIZE + body;
	if( command == COMMAND_LOCAL ){
		parsed.result = e_result::LOCAL;
		return parsed;
	}
	parsed.source_ip = ( static_cast<uint32_t>( data[16] ) << 24 ) | ( static_cast<uint32_t>( data[17] ) << 16 ) |
		( static_cast<uint32_t>( data[18] ) << 8 ) | static_cast<uint32_t>( data[19] );
	parsed.result = e_result::ADDRESS;
	return parsed;
}

} // namespace proxy_header

#endif /* PROXY_HEADER_HPP */
