// [Stingor] Les règles des parties de mini-jeux, éprouvées par des trames forgées.
// Sans serveur ni base :
//   g++ -std=c++17 -Isrc tools/minigame_ranking_test.cpp src/map/minigame_ranking_rules.cpp -o minigame_test && ./minigame_test

#include "../src/map/minigame_ranking_rules.hpp"

#include <cstdio>
#include <vector>

namespace {

int failures = 0;
#define CHECK(condition) \
	do { \
		if (!(condition)) { \
			std::printf("ECHEC ligne %d : %s\n", __LINE__, #condition); \
			++failures; \
		} \
	} while (false)

void shot(std::vector<uint8>& bytes, uint32 step, int16 x, int16 y) {
	for (int shift = 0; shift < 32; shift += 8)
		bytes.push_back(static_cast<uint8>(step >> shift));
	for (const int16 aim : { x, y }) {
		bytes.push_back(static_cast<uint8>(static_cast<uint16>(aim) & 0xFF));
		bytes.push_back(static_cast<uint8>(static_cast<uint16>(aim) >> 8));
	}
}

bool read(uint8 game, const std::vector<uint8>& bytes, s_minigame_moves& moves) {
	return minigame_read_moves(game, bytes.data(), bytes.size(), moves);
}

void modes() {
	CHECK(minigame_mode_known(MINIGAME_ROJEWELED, MINIGAME_MODE_FREE));
	CHECK(!minigame_mode_known(MINIGAME_ROJEWELED, MINIGAME_MODE_DAILY));
	CHECK(!minigame_mode_known(MINIGAME_ROJEWELED, MINIGAME_MODE_AGAIN));
	CHECK(minigame_mode_known(MINIGAME_ROGGLE, MINIGAME_MODE_FREE));
	CHECK(minigame_mode_known(MINIGAME_ROGGLE, MINIGAME_MODE_AGAIN));
	CHECK(!minigame_mode_known(MINIGAME_ROGGLE, 3));
	CHECK(!minigame_mode_known(2, MINIGAME_MODE_FREE));
}

void again() {
	for (const uint32 last : { 0u, 7u, 123456789u, UINT32_MAX }) {
		for (const uint32 drawn : { 0u, 1u, MINIGAME_AGAIN_SEEDS - 1 }) {
			const uint32 seed = minigame_seed_again(last, drawn);
			CHECK(seed % MINIGAME_ROGGLE_FIGURES == last % MINIGAME_ROGGLE_FIGURES);
			CHECK(seed / MINIGAME_ROGGLE_FIGURES == drawn);
		}
	}
}

void rojeweled() {
	s_minigame_moves moves;
	std::vector<uint8> cells(60, 63);
	cells[0] = 0;
	CHECK(read(MINIGAME_ROJEWELED, cells, moves));
	CHECK(moves.text.substr(0, 8) == "0,63,63,");
	CHECK(moves.text.size() == 1 + 59 * 3);
	CHECK(moves.shortest_s == 10);
	cells[59] = 64;
	CHECK(!read(MINIGAME_ROJEWELED, cells, moves));
	CHECK(!read(MINIGAME_ROJEWELED, std::vector<uint8>(59, 1), moves));
	CHECK(!read(MINIGAME_ROJEWELED, std::vector<uint8>(61, 1), moves));
	CHECK(!read(MINIGAME_ROJEWELED, {}, moves));
}

void roggle() {
	s_minigame_moves moves;
	std::vector<uint8> bytes;
	shot(bytes, 29, 3700, 2109);
	shot(bytes, 24000, -5, 32767);
	CHECK(read(MINIGAME_ROGGLE, bytes, moves));
	CHECK(moves.text == "29,3700,2109,24000,-5,32767");
	// Cent secondes de pas : quatre-vingt-dix au moins.
	CHECK(moves.shortest_s == 90);

	bytes.pop_back();
	CHECK(!read(MINIGAME_ROGGLE, bytes, moves));
	CHECK(!read(MINIGAME_ROGGLE, {}, moves));

	std::vector<uint8> backwards;
	shot(backwards, 100, 1, 1);
	shot(backwards, 99, 1, 1);
	CHECK(!read(MINIGAME_ROGGLE, backwards, moves));

	std::vector<uint8> late;
	shot(late, MINIGAME_ROGGLE_MOST_STEPS, 1, 1);
	CHECK(read(MINIGAME_ROGGLE, late, moves));
	late.clear();
	shot(late, MINIGAME_ROGGLE_MOST_STEPS + 1, 1, 1);
	CHECK(!read(MINIGAME_ROGGLE, late, moves));

	std::vector<uint8> many;
	for (size_t count = 0; count < MINIGAME_ROGGLE_MOST_SHOTS; ++count)
		shot(many, static_cast<uint32>(count), 1, 1);
	CHECK(read(MINIGAME_ROGGLE, many, moves));
	shot(many, 1000, 1, 1);
	CHECK(!read(MINIGAME_ROGGLE, many, moves));
	CHECK(!read(2, bytes, moves));
}

void notebook() {
	std::vector<uint32> items;
	const std::vector<uint8> two = { 0xF5, 1, 0, 0, 0, 0, 1, 0 };
	CHECK(minigame_read_items(two.data(), two.size(), 2, items));
	CHECK((items == std::vector<uint32>{ 501, 65536 }));
	CHECK(!minigame_read_items(two.data(), two.size(), 1, items));
	CHECK(items.empty());
	CHECK(!minigame_read_items(two.data(), 7, 2, items));
	CHECK(!minigame_read_items(two.data(), 0, 2, items));
	const std::vector<uint8> twice = { 5, 0, 0, 0, 5, 0, 0, 0 };
	CHECK(!minigame_read_items(twice.data(), twice.size(), 2, items));
	CHECK(items.empty());
	const std::vector<uint8> zero(4, 0);
	CHECK(!minigame_read_items(zero.data(), zero.size(), 2, items));
}

void names() {
	CHECK(minigame_game_id(2, 7) == "C0000000002-0000000007");
	CHECK(minigame_game_id(UINT32_MAX, UINT32_MAX).size() == 22);

	uint8 sum[32];
	const std::string text = "00ff" + std::string(58, '0') + "a1";
	CHECK(minigame_read_sha256(text.c_str(), sum));
	CHECK(sum[0] == 0 && sum[1] == 0xFF && sum[31] == 0xA1);
	CHECK(!minigame_read_sha256(nullptr, sum));
	CHECK(sum[1] == 0);
	CHECK(!minigame_read_sha256("00", sum));
	CHECK(!minigame_read_sha256((std::string(63, '0') + "g").c_str(), sum));
}

} // namespace

int main() {
	modes();
	again();
	rojeweled();
	roggle();
	notebook();
	names();
	if (failures == 0)
		std::printf("Tout est vert.\n");
	return failures == 0 ? 0 : 1;
}
