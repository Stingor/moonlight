// [Stingor] Les gardes des documents de compte, éprouvées par des trames forgées.
// Sans serveur ni base :
//   g++ -std=c++17 -Isrc tools/account_save_test.cpp src/map/account_save_rules.cpp -o save_test && ./save_test

#include "../src/map/account_save_rules.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>

namespace {

int failures = 0;
#define CHECK(condition) \
	do { \
		if (!(condition)) { \
			std::printf("ECHEC ligne %d : %s\n", __LINE__, #condition); \
			++failures; \
		} \
	} while (false)

using step = e_account_save_step;

s_account_save_head head_of(const std::vector<uint8>& bytes) {
	s_account_save_head head;
	head.format = 1;
	head.total = static_cast<uint32>(bytes.size());
	head.sha = account_save_sha256(bytes.data(), bytes.size());
	return head;
}

s_account_save_judged send_at(AccountSaveDesk& desk, uint32 user, uint32 address, const std::vector<uint8>& bytes, int64 now) {
	const s_account_save_head head = head_of(bytes);
	s_account_save_judged last;
	for (size_t at = 0; at < bytes.size(); at += ACCOUNT_SAVE_CHUNK_BYTES) {
		last = desk.put(user, 0, user, address, head, static_cast<uint32>(at), bytes.data() + at,
			std::min(bytes.size() - at, ACCOUNT_SAVE_CHUNK_BYTES), now, 0);
		if (last.step == step::JUDGED)
			break;
	}
	return last;
}

bool refused(const s_account_save_judged& judged, e_account_save_verdict verdict) {
	return judged.step == step::JUDGED && judged.verdict == verdict;
}

std::string sum_of(const std::string& text) {
	const t_account_save_sha256 sum = account_save_sha256(reinterpret_cast<const uint8*>(text.data()), text.size());
	return account_save_hex(sum.data(), sum.size());
}

void sums() {
	CHECK(sum_of("") == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
	CHECK(sum_of("abc") == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
	CHECK(sum_of("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq") == "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
	CHECK(sum_of(std::string(1000000, 'a')) == "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");
}

void whole_save() {
	AccountSaveDesk desk;
	const std::vector<uint8> bytes(ACCOUNT_SAVE_MAX_BYTES, 7);
	CHECK(send_at(desk, 1, 1, bytes, 0).step == step::QUEUED);
	CHECK(refused(send_at(desk, 1, 1, bytes, 60000), ACCOUNT_SAVE_BUSY));
	desk.drop(1, 1); // l'envoi entier survit à la déconnexion
	s_account_save_transfer sent;
	CHECK(desk.next(sent));
	CHECK(sent.bytes == bytes);
	CHECK(desk.held_bytes() == 0);
	CHECK(!desk.next(sent));
}

void forged_frames() {
	const std::vector<uint8> bytes(3000, 1);
	const s_account_save_head good = head_of(bytes);
	struct s_case { uint32 offset; size_t length; };
	for (const s_case& forged : { s_case{ 0, 100 }, s_case{ 2048, 100 }, s_case{ 512, 100 }, s_case{ 0xFFFFFFFF, 100 }, s_case{ 1024, 0 }, s_case{ 1024, 1025 } }) {
		AccountSaveDesk desk;
		CHECK(desk.put(1, 0, 1, 1, good, 0, bytes.data(), 1024, 0, 0).step == step::WAITING);
		const s_account_save_judged judged = desk.put(1, 0, 1, 1, good, forged.offset, bytes.data(), forged.length, 1, 0);
		// Un second décalage 0 n'ouvre rien et n'abîme pas le transfert en cours.
		CHECK(refused(judged, forged.offset == 0 ? ACCOUNT_SAVE_BUSY : ACCOUNT_SAVE_REFUSED));
		CHECK(desk.held_bytes() == (forged.offset == 0 ? bytes.size() : 0u));
		if (forged.offset != 0)
			CHECK(desk.put(1, 0, 1, 1, good, 1024, bytes.data(), 1024, 2, 0).step == step::WAITING);
	}
	for (uint32 total : { 0u, static_cast<uint32>(ACCOUNT_SAVE_MAX_BYTES + 1), 0xFFFFFFFFu }) {
		AccountSaveDesk desk;
		s_account_save_head head = good;
		head.total = total;
		CHECK(refused(desk.put(1, 0, 1, 1, head, 0, bytes.data(), 1024, 0, 0), ACCOUNT_SAVE_REFUSED));
		CHECK(desk.held_bytes() == 0);
	}
	{ // plus d'octets qu'annoncé
		AccountSaveDesk desk;
		s_account_save_head head = good;
		head.total = 10;
		CHECK(refused(desk.put(1, 0, 1, 1, head, 0, bytes.data(), 11, 0, 0), ACCOUNT_SAVE_REFUSED));
		CHECK(desk.held_bytes() == 0);
	}
	{ // l'en-tête change en route
		AccountSaveDesk desk;
		desk.put(1, 0, 1, 1, good, 0, bytes.data(), 1024, 0, 0);
		s_account_save_head head = good;
		head.base_revision = 9;
		CHECK(refused(desk.put(1, 0, 1, 1, head, 1024, bytes.data(), 1024, 1, 0), ACCOUNT_SAVE_REFUSED));
	}
	{ // la somme ne correspond pas
		AccountSaveDesk desk;
		s_account_save_head head = head_of(std::vector<uint8>(10, 1));
		head.sha[0] ^= 1;
		CHECK(refused(desk.put(1, 0, 1, 1, head, 0, bytes.data(), 10, 0, 0), ACCOUNT_SAVE_REFUSED));
		s_account_save_transfer sent;
		CHECK(!desk.next(sent));
	}
	{ // un morceau sans transfert se tait
		AccountSaveDesk desk;
		CHECK(desk.put(1, 0, 1, 1, good, 1024, bytes.data(), 1024, 0, 0).step == step::WAITING);
		CHECK(desk.held_count() == 0);
	}
}

void two_sessions() {
	AccountSaveDesk desk;
	const std::vector<uint8> bytes(2048, 3);
	const s_account_save_head head = head_of(bytes);
	CHECK(desk.put(1, 0, 100, 1, head, 0, bytes.data(), 1024, 0, 0).step == step::WAITING);
	CHECK(refused(desk.put(1, 0, 200, 1, head, 0, bytes.data(), 1024, 1, 0), ACCOUNT_SAVE_BUSY));
	CHECK(desk.put(1, 0, 200, 1, head, 1024, bytes.data(), 1024, 1, 0).step == step::WAITING);
	desk.drop(1, 200); // l'autre session qui part ne jette rien
	CHECK(desk.put(1, 0, 100, 1, head, 1024, bytes.data(), 1024, 2, 0).step == step::QUEUED);
}

void limits() {
	const std::vector<uint8> small(10, 1);
	const std::vector<uint8> big(ACCOUNT_SAVE_MAX_BYTES, 1);
	const s_account_save_head head = head_of(big);
	{ // la cadence survit à la reconnexion
		AccountSaveDesk desk;
		s_account_save_transfer sent;
		CHECK(send_at(desk, 1, 1, small, 0).step == step::QUEUED);
		CHECK(desk.next(sent));
		desk.drop(1, 1);
		CHECK(refused(send_at(desk, 1, 1, small, ACCOUNT_SAVE_PUT_EVERY_MS - 1), ACCOUNT_SAVE_TOO_SOON));
		CHECK(send_at(desk, 1, 1, small, ACCOUNT_SAVE_PUT_EVERY_MS).step == step::QUEUED);
		CHECK(desk.take_get(1, 0, 0));
		CHECK(!desk.take_get(1, 0, ACCOUNT_SAVE_GET_EVERY_MS - 1));
		CHECK(desk.take_get(2, 0, 0));
	}
	{ // les refus usent le plafond du jour
		AccountSaveDesk desk;
		s_account_save_head forged = head;
		forged.total = 0;
		for (uint32 i = 0; i < ACCOUNT_SAVE_PUTS_PER_DAY; ++i)
			desk.put(1, 0, 1, 1, forged, 0, big.data(), 10, 0, 0);
		CHECK(refused(send_at(desk, 1, 1, small, 0), ACCOUNT_SAVE_TOO_SOON));
		CHECK(desk.put(1, 0, 1, 1, head_of(small), 0, small.data(), small.size(), 0, 1).step == step::QUEUED);
	}
	{ // trois transferts par adresse, la mémoire bornée, tout rendu à l'échéance
		AccountSaveDesk desk;
		for (uint32 user = 1; user <= 100; ++user)
			desk.put(user, 0, user, 5, head, 0, big.data(), 1024, 0, 0);
		CHECK(desk.held_count() == ACCOUNT_SAVE_PER_ADDRESS);
		for (uint32 user = 1000; user <= 1100; ++user)
			desk.put(user, 0, user, user, head, 0, big.data(), 1024, 0, 0);
		CHECK(desk.held_bytes() == ACCOUNT_SAVE_HELD_BYTES);
		CHECK(refused(desk.put(5000, 0, 5000, 5000, head, 0, big.data(), 1024, 0, 0), ACCOUNT_SAVE_BUSY));
		desk.expire(ACCOUNT_SAVE_TRANSFER_MS);
		CHECK(desk.held_bytes() == 0);
		CHECK(desk.held_count() == 0);
	}
}

void documents() {
	const std::vector<uint8> bytes(2048, 3);
	const s_account_save_head head = head_of(bytes);
	{ // un document inconnu ne prend ni place ni cadence
		AccountSaveDesk desk;
		for (uint32 document = ACCOUNT_SAVE_DOCUMENTS; document <= 0xFF; ++document) {
			CHECK(refused(desk.put(1, static_cast<uint8>(document), 1, 1, head, 0, bytes.data(), 1024, 0, 0), ACCOUNT_SAVE_REFUSED));
			CHECK(desk.put(1, static_cast<uint8>(document), 1, 1, head, 1024, bytes.data(), 1024, 0, 0).step == step::WAITING);
		}
		CHECK(desk.held_count() == 0);
		CHECK(desk.put(1, 0, 1, 1, head, 0, bytes.data(), 1024, 0, 0).step == step::WAITING);
	}
	{ // un seul transfert par compte ; l'autre document ne l'abîme pas
		AccountSaveDesk desk;
		CHECK(desk.put(1, 0, 1, 1, head, 0, bytes.data(), 1024, 0, 0).step == step::WAITING);
		CHECK(refused(desk.put(1, 1, 1, 1, head, 0, bytes.data(), 1024, 1, 0), ACCOUNT_SAVE_BUSY));
		CHECK(desk.put(1, 1, 1, 1, head, 1024, bytes.data(), 1024, 1, 0).step == step::WAITING);
		CHECK(desk.put(1, 0, 1, 1, head, 1024, bytes.data(), 1024, 2, 0).step == step::QUEUED);
		s_account_save_transfer sent;
		CHECK(desk.next(sent));
		CHECK(sent.document == 0);
		// Les cadences sont propres à chaque document.
		CHECK(desk.put(1, 1, 1, 1, head, 0, bytes.data(), 1024, 3, 0).step == step::WAITING);
		CHECK(desk.put(1, 1, 1, 1, head, 1024, bytes.data(), 1024, 3, 0).step == step::QUEUED);
		CHECK(desk.next(sent));
		CHECK(sent.document == 1);
		CHECK(refused(desk.put(1, 0, 1, 1, head, 0, bytes.data(), 1024, 4, 0), ACCOUNT_SAVE_TOO_SOON));
		CHECK(desk.take_get(1, 0, 0));
		CHECK(desk.take_get(1, 1, 0));
		CHECK(!desk.take_get(1, 1, 1));
	}
}

} // namespace

int main() {
	sums();
	whole_save();
	forged_frames();
	two_sessions();
	limits();
	documents();
	std::printf(failures == 0 ? "documents de compte : tout passe\n" : "documents de compte : %d echec(s)\n", failures);
	return failures == 0 ? 0 : 1;
}
