// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

// [Stingor] Voir minigame_ranking_rules.hpp.

#include "minigame_ranking_rules.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace {

// Les entiers du fil, petit-boutistes quelle que soit la machine.
uint16 minigame_u16(const uint8* bytes) {
	return static_cast<uint16>(bytes[0] | (bytes[1] << 8));
}

uint32 minigame_u32(const uint8* bytes) {
	return static_cast<uint32>(minigame_u16(bytes)) | (static_cast<uint32>(minigame_u16(bytes + 2)) << 16);
}

void minigame_append(std::string& text, int64 number) {
	if (!text.empty())
		text += ',';
	text += std::to_string(number);
}

int32 minigame_hex_digit(char digit) {
	if (digit >= '0' && digit <= '9')
		return digit - '0';
	if (digit >= 'a' && digit <= 'f')
		return digit - 'a' + 10;
	return -1;
}

bool minigame_read_rojeweled(const uint8* bytes, size_t size, s_minigame_moves& moves) {
	if (size != MINIGAME_ROJEWELED_BYTES)
		return false;
	for (size_t at = 0; at < size; ++at) {
		if (bytes[at] >= MINIGAME_ROJEWELED_CELLS)
			return false;
		minigame_append(moves.text, bytes[at]);
	}
	moves.shortest_s = MINIGAME_ROJEWELED_SHORTEST_S;
	return true;
}

bool minigame_read_roggle(const uint8* bytes, size_t size, s_minigame_moves& moves) {
	if (size == 0 || size % MINIGAME_ROGGLE_SHOT_BYTES != 0 || size > MINIGAME_MOST_MOVE_BYTES)
		return false;
	uint32 last_step = 0;
	for (size_t at = 0; at < size; at += MINIGAME_ROGGLE_SHOT_BYTES) {
		const uint32 step = minigame_u32(bytes + at);
		if (step < last_step || step > MINIGAME_ROGGLE_MOST_STEPS)
			return false;
		last_step = step;
		minigame_append(moves.text, step);
		minigame_append(moves.text, static_cast<int16>(minigame_u16(bytes + at + 4)));
		minigame_append(moves.text, static_cast<int16>(minigame_u16(bytes + at + 6)));
	}
	// Neuf dixièmes de la durée des pas : l'horloge du client et la nôtre ne
	// battent pas tout à fait ensemble.
	moves.shortest_s = static_cast<int64>(last_step) * 9 / (10 * MINIGAME_ROGGLE_STEPS_PER_SECOND);
	return true;
}

} // namespace

uint32 minigame_seed_again(uint32 last_seed, uint32 drawn) {
	return drawn % MINIGAME_AGAIN_SEEDS * MINIGAME_ROGGLE_FIGURES + last_seed % MINIGAME_ROGGLE_FIGURES;
}

bool minigame_mode_known(uint8 game, uint8 mode) {
	if (game == MINIGAME_ROJEWELED)
		return mode == MINIGAME_MODE_FREE;
	return game == MINIGAME_ROGGLE && mode <= MINIGAME_MODE_AGAIN;
}

bool minigame_read_moves(uint8 game, const uint8* bytes, size_t size, s_minigame_moves& moves) {
	moves = s_minigame_moves();
	if (game == MINIGAME_ROJEWELED)
		return minigame_read_rojeweled(bytes, size, moves);
	return game == MINIGAME_ROGGLE && minigame_read_roggle(bytes, size, moves);
}

bool minigame_read_items(const uint8* bytes, size_t size, size_t most, std::vector<uint32>& items) {
	items.clear();
	if (size == 0 || size % sizeof(uint32) != 0 || size / sizeof(uint32) > most)
		return false;
	for (size_t at = 0; at < size; at += sizeof(uint32)) {
		const uint32 item_id = minigame_u32(bytes + at);
		if (item_id == 0 || (!items.empty() && item_id <= items.back())) {
			items.clear();
			return false;
		}
		items.push_back(item_id);
	}
	return true;
}

std::string minigame_game_id(uint32 user_id, uint32 ticket) {
	char id[27];
	std::snprintf(id, sizeof(id), "C%010u-%010u", user_id, ticket);
	return id;
}

bool minigame_read_sha256(const char* text, uint8 (&sum)[32]) {
	std::memset(sum, 0, sizeof(sum));
	if (text == nullptr || std::strlen(text) != 2 * sizeof(sum))
		return false;
	uint8 read[sizeof(sum)];
	for (size_t at = 0; at < sizeof(sum); ++at) {
		const int32 high = minigame_hex_digit(text[2 * at]);
		const int32 low = minigame_hex_digit(text[2 * at + 1]);
		if (high < 0 || low < 0)
			return false;
		read[at] = static_cast<uint8>(high * 16 + low);
	}
	std::copy(read, read + sizeof(read), sum);
	return true;
}
