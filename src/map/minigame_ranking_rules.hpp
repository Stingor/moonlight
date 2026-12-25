// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

// [Stingor] LES RÈGLES DES PARTIES DE MINI-JEUX que le serveur vérifie avant de
// les ranger. Des fonctions pures, sans session, sans base ni horloge.
// minigame_ranking.cpp les emploie, et tools/minigame_ranking_test.cpp les
// éprouve.
//
// 🔴 LE SERVEUR NE JUGE QUE LA FORME : le site rejoue la partie et en trouve le
// score (App\Services\MinigameScores de moonlight-web). Les bornes d'ici sont
// celles du site, qui reçoit les mêmes parties de ses navigateurs.

#ifndef MAP_MINIGAME_RANKING_RULES_HPP
#define MAP_MINIGAME_RANKING_RULES_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include <common/cbasetypes.hpp>

// Les jeux du fil (champ `game`).
enum e_minigame : uint8 {
	MINIGAME_ROJEWELED = 0,
	MINIGAME_ROGGLE    = 1,
};

// Ce qu'une demande de partie veut (champ `mode`).
enum e_minigame_mode : uint8 {
	MINIGAME_MODE_FREE  = 0, ///< une partie libre
	MINIGAME_MODE_DAILY = 1, ///< le défi du jour, à Roggle
	MINIGAME_MODE_AGAIN = 2, ///< le dessin de la dernière partie libre, à Roggle, sur une graine neuve
};

// Une partie rendue plus de 24 h après son ouverture ne compte plus.
static constexpr int64 MINIGAME_LONGEST_GAME_S = 86400;
static constexpr int64 MINIGAME_DAY_S = 86400;

// Rojeweled : trente échanges de deux cases, une case par octet.
static constexpr size_t MINIGAME_ROJEWELED_BYTES = 60;
static constexpr uint8 MINIGAME_ROJEWELED_CELLS = 64;
// Les animations seules de trente échanges durent plus que cela.
static constexpr int64 MINIGAME_ROJEWELED_SHORTEST_S = 10;

// Roggle : un tir est le pas de physique où il part (uint32) et le point visé, en
// seizièmes de pixel (deux int16).
static constexpr size_t MINIGAME_ROGGLE_SHOT_BYTES = 8;
static constexpr size_t MINIGAME_ROGGLE_MOST_SHOTS = 200;
static constexpr uint32 MINIGAME_ROGGLE_STEPS_PER_SECOND = 240;
static constexpr uint32 MINIGAME_ROGGLE_MOST_STEPS = 3600 * MINIGAME_ROGGLE_STEPS_PER_SECOND;

// Les plus longs coups que le fil porte.
static constexpr size_t MINIGAME_MOST_MOVE_BYTES = MINIGAME_ROGGLE_SHOT_BYTES * MINIGAME_ROGGLE_MOST_SHOTS;

// Roggle a cinq figures dessinées ; la graine choisit la sienne par son reste.
static constexpr uint32 MINIGAME_ROGGLE_FIGURES = 5;
// `drawn` se tire sous ce compte pour minigame_seed_again.
static constexpr uint32 MINIGAME_AGAIN_SEEDS = UINT32_MAX / MINIGAME_ROGGLE_FIGURES;

// LA GRAINE D'UN DESSIN REJOUÉ : neuve, mais de la même figure que `last_seed`.
uint32 minigame_seed_again(uint32 last_seed, uint32 drawn);

// Vrai si ce jeu connaît ce mode.
bool minigame_mode_known(uint8 game, uint8 mode);

// Les coups d'une partie, tels que la table les range.
struct s_minigame_moves {
	std::string text;     ///< des entiers séparés par des virgules
	int64 shortest_s = 0; ///< le temps qu'il faut au moins pour les jouer
};

// LIT LES COUPS `bytes` d'une partie de `game`. Faux s'ils n'ont pas la forme
// d'une partie : rien n'est alors à ranger.
bool minigame_read_moves(uint8 game, const uint8* bytes, size_t size, s_minigame_moves& moves);

// LIT UN MORCEAU DE CARNET : un à `most` objets, des uint32 strictement croissants.
// Faux, et `items` vide, sinon.
bool minigame_read_items(const uint8* bytes, size_t size, size_t most, std::vector<uint32>& items);

// L'IDENTIFIANT d'une partie du client dans `minigame_game` : son compte et son
// jeton. Aucun jeton ne se garde donc en mémoire, et un redémarrage n'en perd
// aucun. Il ne ressemble à aucun de ceux du site, des ULID.
std::string minigame_game_id(uint32 user_id, uint32 ticket);

// Une somme SHA-256 en hexadécimal, en octets. Faux, et `sum` à zéro, si le texte
// n'en est pas une.
bool minigame_read_sha256(const char* text, uint8 (&sum)[32]);

#endif // MAP_MINIGAME_RANKING_RULES_HPP
