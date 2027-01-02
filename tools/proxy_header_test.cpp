// [Stingor] L'en-tete du relais TLS, eprouve par des octets forges. Sans serveur :
//   g++ -std=c++17 -Isrc tools/proxy_header_test.cpp -o proxy_test && ./proxy_test

#include "../src/common/proxy_header.hpp"

#include <cstdio>
#include <vector>

namespace {

using proxy_header::e_result;

int failures = 0;
#define CHECK(condition) \
	do { \
		if (!(condition)) { \
			std::printf("ECHEC ligne %d : %s\n", __LINE__, #condition); \
			++failures; \
		} \
	} while (false)

std::vector<uint8_t> header(uint8_t command, uint8_t family, const std::vector<uint8_t>& body) {
	std::vector<uint8_t> bytes(proxy_header::SIGNATURE, proxy_header::SIGNATURE + proxy_header::SIGNATURE_SIZE);
	bytes.push_back(command);
	bytes.push_back(family);
	bytes.push_back(static_cast<uint8_t>(body.size() >> 8));
	bytes.push_back(static_cast<uint8_t>(body.size()));
	bytes.insert(bytes.end(), body.begin(), body.end());
	return bytes;
}

// 203.0.113.7:50000 vers 127.0.0.1:16900.
const std::vector<uint8_t> ipv4_body = { 203, 0, 113, 7, 127, 0, 0, 1, 0xC3, 0x50, 0x42, 0x04 };
constexpr uint32_t player_ip = 0xCB007107;

proxy_header::s_parsed parse(const std::vector<uint8_t>& bytes) {
	return proxy_header::parse(bytes.data(), bytes.size());
}

} // namespace

int main() {
	// L'adresse du joueur, et rien de plus retire que l'en-tete.
	std::vector<uint8_t> whole = header(0x21, 0x11, ipv4_body);
	const size_t header_size = whole.size();
	whole.push_back(0x64);
	whole.push_back(0x00);
	CHECK(parse(whole).result == e_result::ADDRESS);
	CHECK(parse(whole).source_ip == player_ip);
	CHECK(parse(whole).size == header_size);

	// Coupe n'importe ou, il attend la suite.
	for (size_t cut = 1; cut < header_size; ++cut) {
		CHECK(proxy_header::parse(whole.data(), cut).result == e_result::INCOMPLETE);
	}

	// Les extensions s'ignorent mais se retirent.
	std::vector<uint8_t> extended = ipv4_body;
	extended.insert(extended.end(), { 0x03, 0x00, 0x01, 0xFF });
	CHECK(parse(header(0x21, 0x11, extended)).result == e_result::ADDRESS);
	CHECK(parse(header(0x21, 0x11, extended)).size == proxy_header::FIXED_SIZE + extended.size());

	// Un test de vie du relais.
	CHECK(parse(header(0x20, 0x00, {})).result == e_result::LOCAL);
	CHECK(parse(header(0x20, 0x00, {})).size == proxy_header::FIXED_SIZE);

	// Une connexion directe : CA_LOGIN, et un paquet entre serveurs.
	CHECK(parse({ 0x64, 0x00, 0x01 }).result == e_result::ABSENT);
	CHECK(parse({ 0x10, 0x27 }).result == e_result::ABSENT);
	CHECK(parse({ 0x0D, 0x0A, 0x01 }).result == e_result::ABSENT);

	// Ce qui ne se lit pas se refuse : version, commande, famille, tailles.
	CHECK(parse(header(0x11, 0x11, ipv4_body)).result == e_result::INVALID);
	CHECK(parse(header(0x22, 0x11, ipv4_body)).result == e_result::INVALID);
	CHECK(parse(header(0x21, 0x21, std::vector<uint8_t>(36))).result == e_result::INVALID);
	CHECK(parse(header(0x21, 0x11, { 203, 0, 113 })).result == e_result::INVALID);
	CHECK(parse(header(0x21, 0x11, std::vector<uint8_t>(proxy_header::MAX_BODY_SIZE + 1))).result == e_result::INVALID);

	// Seule cette machine est crue.
	CHECK(proxy_header::is_trusted_peer(0x7F000001));
	CHECK(!proxy_header::is_trusted_peer(0xC0A8010D));
	CHECK(!proxy_header::is_trusted_peer(player_ip));

	if (failures == 0) {
		std::printf("proxy_header : tout passe\n");
	}
	return failures == 0 ? 0 : 1;
}
