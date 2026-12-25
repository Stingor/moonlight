// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

// [Stingor] LE CLASSEMENT DES MINI-JEUX, commun à moonclient et au site (0x0F96 à
// 0x0F9F, voir packets_struct.hpp ; ADR 0178 de moonclient).
//
// Rojeweled et Roggle se jouent entièrement dans le client. Une partie classée
// part d'un JETON et d'une GRAINE que ce fichier délivre (BEGIN -> TICKET) et
// finit par ses COUPS (END -> RESULT), rangés dans `minigame_game`. Le site, qui
// ouvre et range les siennes dans la même table, rejoue les unes et les autres
// chaque minute, et lui seul écrit le score, le classement et le carnet.
//
// 🔴 LES MÊMES RÈGLES QUE LE SITE (App\Services\MinigameScores et RoggleScores) :
// une seule partie ouverte par compte et par jeu — en ouvrir une abandonne la
// précédente, où qu'elle se joue —, rendue dans les 24 h et pas plus vite qu'elle
// ne se joue. Changer l'un sans l'autre avantage un des deux côtés.
//
// LE CARNET DU PC (IMPORT) : avant ces tables, chaque client tenait seul son carnet
// de Roggle. Un compte le verse une fois, et `minigame_import` s'en souvient. Ces
// objets-là, rien ne les prouve.
//
// La partie ouverte vit EN BASE : un redémarrage du serveur n'en perd aucune.
// Seul le dessin de la dernière partie libre, que « rejouer » reprend, est en
// mémoire.
//
// 🔴 RIEN NE PART, RIEN N'EST ENTENDU, sans une session vérifiée et chargée. Le
// client n'émet rien avant d'avoir lu MOONCLIENT_RULE_MINIGAME_RANKING.

#include <algorithm>
#include <cinttypes>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <unordered_map>
#include <vector>

#include <common/cbasetypes.hpp>
#include <common/nullpo.hpp>
#include <common/random.hpp>
#include <common/showmsg.hpp>
#include <common/socket.hpp>
#include <common/sql.hpp>
#include <common/strlib.hpp>

#include "clif.hpp"
#include "map.hpp" // mmysql_handle
#include "minigame_ranking_rules.hpp"
#include "packets.hpp"
#include "pc.hpp"

namespace {

// Les tailles du contrat, que le client épingle à l'octet.
static_assert(sizeof(PACKET_CZ_MOONLIGHT_MINIGAME_BEGIN) == 9);
static_assert(sizeof(PACKET_ZC_MOONLIGHT_MINIGAME_TICKET) == 63);
static_assert(sizeof(PACKET_CZ_MOONLIGHT_MINIGAME_END) == 9);
static_assert(sizeof(PACKET_ZC_MOONLIGHT_MINIGAME_RESULT) == 9);
static_assert(sizeof(PACKET_CZ_MOONLIGHT_MINIGAME_BOARD) == 6);
static_assert(sizeof(PACKET_ZC_MOONLIGHT_MINIGAME_BOARD) == 16);
static_assert(sizeof(PACKET_ZC_MOONLIGHT_MINIGAME_BOARD_entry) == 68);
static_assert(sizeof(PACKET_CZ_MOONLIGHT_MINIGAME_NOTEBOOK) == 4);
static_assert(sizeof(PACKET_ZC_MOONLIGHT_MINIGAME_NOTEBOOK) == 9);
static_assert(sizeof(PACKET_CZ_MOONLIGHT_MINIGAME_IMPORT) == 5);
static_assert(sizeof(PACKET_ZC_MOONLIGHT_MINIGAME_IMPORTED) == 9);

// Les verdicts et résultats du fil. ⚠ Valeurs sur le fil : on AJOUTE en fin.
enum e_minigame_ticket_result : uint8 {
	MINIGAME_TICKET_GRANTED          = 0,
	MINIGAME_TICKET_UNKNOWN          = 1, ///< version de règles, jeu ou mode inconnu
	MINIGAME_TICKET_UNLINKED_ACCOUNT = 2, ///< user_id 0
	MINIGAME_TICKET_TOO_SOON         = 3,
	MINIGAME_TICKET_NO_CHALLENGE     = 4, ///< le site n'a pas encore tiré le défi du jour
	MINIGAME_TICKET_FAILED           = 5, ///< la base ne répond pas
};
enum e_minigame_verdict : uint8 {
	MINIGAME_VERDICT_RECEIVED = 0, ///< rangée, ou déjà rangée : le site la rejoue
	MINIGAME_VERDICT_UNKNOWN  = 1, ///< jeton inconnu, abandonné, ou déjà jugé
	MINIGAME_VERDICT_REFUSED  = 2, ///< coups mal formés, partie trop vieille ou trop rapide
	MINIGAME_VERDICT_RETRY    = 3, ///< hors cadence, ou la base ne répond pas : à redire
};

enum e_minigame_import_verdict : uint8 {
	MINIGAME_IMPORT_RECEIVED = 0, ///< ce morceau est au carnet
	MINIGAME_IMPORT_CLOSED   = 1, ///< ce compte a fini de verser, à l'instant ou autrefois
	MINIGAME_IMPORT_REFUSED  = 2, ///< morceau mal formé, ou user_id 0
	MINIGAME_IMPORT_RETRY    = 3, ///< hors cadence, base muette, ou liste des objets pas encore dressée
};

// Les tableaux du fil (champ `board`).
enum e_minigame_board : uint8 {
	MINIGAME_BOARD_FREE  = 0,
	MINIGAME_BOARD_DAILY = 1, ///< le défi du jour, à Roggle
};

// Les lignes d'un tableau, comme sur le site.
constexpr size_t MINIGAME_BOARD_LINES = 10;
// Une partie libre de Roggle se joue sur le plateau d'un objet deux fois sur trois.
constexpr int32 MINIGAME_ITEM_BOARD_THIRDS = 2;
// Les objets d'un carnet qui tiennent dans une trame.
constexpr uint32 MINIGAME_NOTEBOOK_MOST = 8000;
// Les tables sans lesquelles le service se tait.
constexpr uint32 MINIGAME_TABLES = 5;

bool minigame_tables_ready = false;

// Un plateau à jouer.
struct s_minigame_board {
	uint32 seed = 0;
	uint32 item_id = 0; ///< 0 : un plateau dessiné
	uint32 day = 0;     ///< 0 : une partie libre
	uint8 image_sha256[32] = {};
};

// Le dessin de la dernière partie libre de Roggle, par compte Moonlight.
std::unordered_map<uint32, s_minigame_board> minigame_last_boards;

int64 minigame_now_utc() {
	return static_cast<int64>(std::time(nullptr));
}

bool minigame_heard(const map_session_data& sd) {
	return minigame_tables_ready && sd.state.client_verified && sd.state.pc_loaded;
}

const char* minigame_name(uint8 game) {
	return game == MINIGAME_ROGGLE ? "roggle" : "rojeweled";
}

uint32 minigame_column_u32(size_t column) {
	char* data = nullptr;
	Sql_GetData(mmysql_handle, column, &data, nullptr);
	return data != nullptr ? static_cast<uint32>(strtoul(data, nullptr, 10)) : 0;
}

template <typename T>
void minigame_send(const map_session_data& sd, const T& packet) {
	const int32 fd = sd.fd;
	if (!session_isActive(fd))
		return;
	WFIFOHEAD(fd, sizeof(packet));
	memcpy(WFIFOP(fd, 0), &packet, sizeof(packet));
	WFIFOSET(fd, sizeof(packet));
}

void minigame_send_ticket(const map_session_data& sd, e_minigame_ticket_result result, uint8 game, uint8 mode, uint32 ticket = 0,
	const s_minigame_board& board = s_minigame_board()) {
	PACKET_ZC_MOONLIGHT_MINIGAME_TICKET packet{};
	packet.packetType   = HEADER_ZC_MOONLIGHT_MINIGAME_TICKET;
	packet.packetLength = static_cast<int16>(sizeof(packet));
	packet.result       = result;
	packet.game         = game;
	packet.mode         = mode;
	packet.ticket       = ticket;
	packet.seed         = board.seed;
	packet.item_id      = board.item_id;
	packet.day          = board.day;
	packet.server_utc   = minigame_now_utc();
	memcpy(packet.image_sha256, board.image_sha256, sizeof(packet.image_sha256));
	minigame_send(sd, packet);
}

void minigame_send_result(const map_session_data& sd, uint32 ticket, e_minigame_verdict verdict) {
	PACKET_ZC_MOONLIGHT_MINIGAME_RESULT packet{};
	packet.packetType   = HEADER_ZC_MOONLIGHT_MINIGAME_RESULT;
	packet.packetLength = static_cast<int16>(sizeof(packet));
	packet.ticket       = ticket;
	packet.verdict      = verdict;
	minigame_send(sd, packet);
}

// Tire un objet jouable et la somme de son image ; `board` reste un plateau
// dessiné si la liste est vide. `unseen_by` écarte les objets du carnet de ce
// compte ; 0 : aucun. Faux si la base ne répond pas.
bool minigame_draw_item(uint32 unseen_by, s_minigame_board& board) {
	if (SQL_SUCCESS != Sql_Query(mmysql_handle,
		"SELECT `i`.`item_id`, `i`.`image_sha256` FROM `minigame_item` AS `i`"
		" LEFT JOIN `minigame_revealed` AS `r` ON `r`.`user_id` = '%u' AND `r`.`item_id` = `i`.`item_id`"
		" WHERE `r`.`item_id` IS NULL ORDER BY RAND() LIMIT 1", unseen_by)) {
		Sql_ShowDebug(mmysql_handle);
		return false;
	}
	if (SQL_SUCCESS == Sql_NextRow(mmysql_handle)) {
		char* sum = nullptr;
		board.item_id = minigame_column_u32(0);
		Sql_GetData(mmysql_handle, 1, &sum, nullptr);
		minigame_read_sha256(sum, board.image_sha256);
	}
	Sql_FreeResult(mmysql_handle);
	return true;
}

// Le plateau du défi de ce jour. `found` : le site l'a tiré. Faux si la base ne
// répond pas. Une somme à zéro : l'image a quitté la liste depuis le tirage.
bool minigame_read_day(uint32 day, s_minigame_board& board, bool& found) {
	found = false;
	if (SQL_SUCCESS != Sql_Query(mmysql_handle,
		"SELECT `d`.`seed`, `d`.`item_id`, `i`.`image_sha256` FROM `minigame_day` AS `d`"
		" LEFT JOIN `minigame_item` AS `i` ON `i`.`item_id` = `d`.`item_id` WHERE `d`.`day` = '%u'", day)) {
		Sql_ShowDebug(mmysql_handle);
		return false;
	}
	if (SQL_SUCCESS == Sql_NextRow(mmysql_handle)) {
		char* sum = nullptr;
		found = true;
		board.seed = minigame_column_u32(0);
		board.item_id = minigame_column_u32(1);
		board.day = day;
		Sql_GetData(mmysql_handle, 2, &sum, nullptr);
		minigame_read_sha256(sum, board.image_sha256);
	}
	Sql_FreeResult(mmysql_handle);
	return true;
}

// Un nombre, ou NULL quand il vaut 0.
std::string minigame_sql_or_null(uint32 number) {
	return number != 0 ? "'" + std::to_string(number) + "'" : "NULL";
}

// Ouvre la partie, et abandonne celle que ce compte avait ouverte à ce jeu : on ne
// met pas de graines de côté pour choisir la meilleure.
bool minigame_open(uint32 user_id, uint8 game, uint32 ticket, const s_minigame_board& board) {
	const char* name = minigame_name(game);
	if (SQL_SUCCESS != Sql_Query(mmysql_handle,
		"DELETE FROM `minigame_game` WHERE `user_id` = '%u' AND `game` = '%s' AND `status` = 'open'", user_id, name)
	||  SQL_SUCCESS != Sql_Query(mmysql_handle,
		"INSERT INTO `minigame_game` (`id`, `user_id`, `game`, `ruleset`, `source`, `seed`, `item_id`, `day`, `started_at`)"
		" VALUES ('%s', '%u', '%s', '%u', 'client', '%u', %s, %s, %" PRId64 ")",
		minigame_game_id(user_id, ticket).c_str(), user_id, name, static_cast<uint32>(MOONLIGHT_MINIGAME_RULESET), board.seed,
		minigame_sql_or_null(board.item_id).c_str(), minigame_sql_or_null(board.day).c_str(), minigame_now_utc())) {
		Sql_ShowDebug(mmysql_handle);
		return false;
	}
	return true;
}

// Le jeu d'une partie de ce compte et si elle est encore ouverte. `found` : elle
// existe. Faux si la base ne répond pas.
bool minigame_find(uint32 user_id, const std::string& id, bool& found, uint8& game, bool& open) {
	found = false;
	if (SQL_SUCCESS != Sql_Query(mmysql_handle,
		"SELECT `game` = 'roggle', `status` = 'open' FROM `minigame_game` WHERE `id` = '%s' AND `user_id` = '%u'", id.c_str(), user_id)) {
		Sql_ShowDebug(mmysql_handle);
		return false;
	}
	if (SQL_SUCCESS == Sql_NextRow(mmysql_handle)) {
		found = true;
		game = minigame_column_u32(0) != 0 ? MINIGAME_ROGGLE : MINIGAME_ROJEWELED;
		open = minigame_column_u32(1) != 0;
	}
	Sql_FreeResult(mmysql_handle);
	return true;
}

void minigame_send_imported(const map_session_data& sd, uint32 first, e_minigame_import_verdict verdict) {
	PACKET_ZC_MOONLIGHT_MINIGAME_IMPORTED packet{};
	packet.packetType   = HEADER_ZC_MOONLIGHT_MINIGAME_IMPORTED;
	packet.packetLength = static_cast<int16>(sizeof(packet));
	packet.first        = first;
	packet.verdict      = verdict;
	minigame_send(sd, packet);
}

// Combien d'objets se jouent. Faux si la base ne répond pas.
bool minigame_count_items(uint32& total) {
	total = 0;
	if (SQL_SUCCESS != Sql_QueryStr(mmysql_handle, "SELECT COUNT(*) FROM `minigame_item`")) {
		Sql_ShowDebug(mmysql_handle);
		return false;
	}
	if (SQL_SUCCESS == Sql_NextRow(mmysql_handle))
		total = minigame_column_u32(0);
	Sql_FreeResult(mmysql_handle);
	return true;
}

// Ce compte a déjà versé le carnet de son PC. Faux si la base ne répond pas.
bool minigame_import_closed(uint32 user_id, bool& closed) {
	closed = false;
	if (SQL_SUCCESS != Sql_Query(mmysql_handle, "SELECT 1 FROM `minigame_import` WHERE `user_id` = '%u'", user_id)) {
		Sql_ShowDebug(mmysql_handle);
		return false;
	}
	closed = SQL_SUCCESS == Sql_NextRow(mmysql_handle);
	Sql_FreeResult(mmysql_handle);
	return true;
}

// Verse un morceau, et ferme le versement sur le dernier. Un morceau redit ne
// change rien. Un objet qui ne se joue pas n'entre pas.
e_minigame_import_verdict minigame_import(uint32 user_id, const std::vector<uint32>& items, bool last) {
	bool closed = false;
	uint32 total = 0;
	if (!minigame_import_closed(user_id, closed))
		return MINIGAME_IMPORT_RETRY;
	if (closed)
		return MINIGAME_IMPORT_CLOSED;
	// ⚠ SANS LISTE, tout serait écarté et le versement perdu : le site la dresse.
	if (!minigame_count_items(total) || total == 0)
		return MINIGAME_IMPORT_RETRY;
	std::string list;
	for (const uint32 item_id : items) {
		if (!list.empty())
			list += ',';
		list += std::to_string(item_id);
	}
	if (SQL_SUCCESS != Sql_Query(mmysql_handle,
		"INSERT IGNORE INTO `minigame_revealed` (`user_id`, `item_id`, `revealed_at`)"
		" SELECT '%u', `item_id`, %" PRId64 " FROM `minigame_item` WHERE `item_id` IN (%s)", user_id, minigame_now_utc(), list.c_str())) {
		Sql_ShowDebug(mmysql_handle);
		return MINIGAME_IMPORT_RETRY;
	}
	if (!last)
		return MINIGAME_IMPORT_RECEIVED;
	if (SQL_SUCCESS != Sql_Query(mmysql_handle,
		"INSERT IGNORE INTO `minigame_import` (`user_id`, `imported_at`) VALUES ('%u', %" PRId64 ")", user_id, minigame_now_utc())) {
		Sql_ShowDebug(mmysql_handle);
		return MINIGAME_IMPORT_RETRY;
	}
	return MINIGAME_IMPORT_CLOSED;
}

// La clause WHERE d'un tableau : le jeu, puis le jour ou les parties libres.
std::string minigame_board_where(uint8 game, uint8 board) {
	std::string where = "`game` = '";
	where += minigame_name(game);
	where += "' AND `status` = 'ranked' AND `day` ";
	if (board == MINIGAME_BOARD_DAILY)
		where += "= '" + std::to_string(minigame_now_utc() / MINIGAME_DAY_S) + "'";
	else
		where += "IS NULL";
	return where;
}

} // namespace

uint16 minigame_ranking_ruleset() {
	return minigame_tables_ready ? MOONLIGHT_MINIGAME_RULESET : 0;
}

void do_init_minigame_ranking() {
	uint32 found = 0;
	if (SQL_SUCCESS != Sql_QueryStr(mmysql_handle,
		"SELECT COUNT(*) FROM `information_schema`.`TABLES` WHERE `TABLE_SCHEMA` = DATABASE()"
		" AND `TABLE_NAME` IN ('minigame_game', 'minigame_day', 'minigame_item', 'minigame_revealed', 'minigame_import')")) {
		Sql_ShowDebug(mmysql_handle);
	} else if (SQL_SUCCESS == Sql_NextRow(mmysql_handle)) {
		found = minigame_column_u32(0);
	}
	Sql_FreeResult(mmysql_handle);
	minigame_tables_ready = found == MINIGAME_TABLES;
	if (!minigame_tables_ready)
		ShowWarning("minigame_ranking: tables absentes (sql-files/moonlight_minigames.sql), les mini-jeux ne se classent pas.\n");
}

// Dans l'ordre : la cadence, la version et le mode, le compte, le plateau.
void clif_parse_moonlight_minigame_begin(int32 fd, map_session_data* sd) {
	nullpo_retv(sd);
	if (!minigame_heard(*sd))
		return;
	const PACKET_CZ_MOONLIGHT_MINIGAME_BEGIN* p = reinterpret_cast<const PACKET_CZ_MOONLIGHT_MINIGAME_BEGIN*>(RFIFOP(fd, 0));
	const uint8 game = p->game;
	const uint8 flags = p->flags;
	uint8 mode = p->mode;

	// Le refus a sa propre cadence : un flot de BEGIN ne devient pas un flot de TICKET.
	if (!clif_moonlight_throttle_pass(*sd, MOONLIGHT_THROTTLE_MINIGAME_TICKET)) {
		if (clif_moonlight_throttle_pass(*sd, MOONLIGHT_THROTTLE_MINIGAME_REFUSAL))
			minigame_send_ticket(*sd, MINIGAME_TICKET_TOO_SOON, game, mode);
		return;
	}
	if (p->ruleset != MOONLIGHT_MINIGAME_RULESET || !minigame_mode_known(game, mode)) {
		minigame_send_ticket(*sd, MINIGAME_TICKET_UNKNOWN, game, mode);
		return;
	}
	const uint32 user_id = sd->status.user_id;
	if (user_id == 0) {
		minigame_send_ticket(*sd, MINIGAME_TICKET_UNLINKED_ACCOUNT, game, mode);
		return;
	}

	s_minigame_board board;
	board.seed = rnd_value<uint32>(0, UINT32_MAX);
	if (mode == MINIGAME_MODE_DAILY) {
		bool drawn = false;
		if (!minigame_read_day(static_cast<uint32>(minigame_now_utc() / MINIGAME_DAY_S), board, drawn)) {
			minigame_send_ticket(*sd, MINIGAME_TICKET_FAILED, game, mode);
			return;
		}
		if (!drawn) {
			minigame_send_ticket(*sd, MINIGAME_TICKET_NO_CHALLENGE, game, mode);
			return;
		}
	} else if (game == MINIGAME_ROGGLE) {
		const auto last = minigame_last_boards.find(user_id);
		if (mode == MINIGAME_MODE_AGAIN && last != minigame_last_boards.end()) {
			board.item_id = last->second.item_id;
			board.seed = minigame_seed_again(last->second.seed, rnd_value<uint32>(0, MINIGAME_AGAIN_SEEDS - 1));
		} else {
			// Sans dessin à redonner, « rejouer » est une partie neuve, et le dit.
			mode = MINIGAME_MODE_FREE;
			if ((flags & MOONLIGHT_MINIGAME_DRAWN_BOARD) == 0 && rnd_value<int32>(1, 3) <= MINIGAME_ITEM_BOARD_THIRDS) {
				const bool skip = (flags & MOONLIGHT_MINIGAME_SKIP_REVEALED) != 0;
				// Un carnet complet rend tous les objets : il reste de quoi jouer.
				if (!minigame_draw_item(skip ? user_id : 0, board) || (skip && board.item_id == 0 && !minigame_draw_item(0, board))) {
					minigame_send_ticket(*sd, MINIGAME_TICKET_FAILED, game, mode);
					return;
				}
			}
		}
	}

	const uint32 ticket = rnd_value<uint32>(1, UINT32_MAX);
	if (!minigame_open(user_id, game, ticket, board)) {
		minigame_send_ticket(*sd, MINIGAME_TICKET_FAILED, game, mode);
		return;
	}
	if (game == MINIGAME_ROGGLE && mode != MINIGAME_MODE_DAILY)
		minigame_last_boards[user_id] = board;
	minigame_send_ticket(*sd, MINIGAME_TICKET_GRANTED, game, mode, ticket, board);
}

void clif_parse_moonlight_minigame_end(int32 fd, map_session_data* sd) {
	nullpo_retv(sd);
	if (!minigame_heard(*sd))
		return;
	const PACKET_CZ_MOONLIGHT_MINIGAME_END* p = reinterpret_cast<const PACKET_CZ_MOONLIGHT_MINIGAME_END*>(RFIFOP(fd, 0));
	if (p->packetLength < static_cast<int16>(sizeof(*p)))
		return;
	const uint32 ticket = p->ticket;
	const uint32 user_id = sd->status.user_id;
	if (!clif_moonlight_throttle_pass(*sd, MOONLIGHT_THROTTLE_MINIGAME_END)) {
		if (clif_moonlight_throttle_pass(*sd, MOONLIGHT_THROTTLE_MINIGAME_REFUSAL))
			minigame_send_result(*sd, ticket, MINIGAME_VERDICT_RETRY);
		return;
	}
	s_minigame_moves moves;
	if (!minigame_read_moves(p->game, RFIFOP(fd, sizeof(*p)), static_cast<size_t>(p->packetLength) - sizeof(*p), moves)) {
		minigame_send_result(*sd, ticket, MINIGAME_VERDICT_REFUSED);
		return;
	}

	const std::string id = minigame_game_id(user_id, ticket);
	bool found = false, open = false;
	uint8 game = MINIGAME_ROJEWELED;
	if (!minigame_find(user_id, id, found, game, open)) {
		minigame_send_result(*sd, ticket, MINIGAME_VERDICT_RETRY);
		return;
	}
	if (!found) {
		minigame_send_result(*sd, ticket, MINIGAME_VERDICT_UNKNOWN);
		return;
	}
	if (!open) {
		// Le RESULT s'était perdu en route.
		minigame_send_result(*sd, ticket, MINIGAME_VERDICT_RECEIVED);
		return;
	}
	if (game != p->game) {
		minigame_send_result(*sd, ticket, MINIGAME_VERDICT_REFUSED);
		return;
	}
	const int64 now = minigame_now_utc();
	if (SQL_SUCCESS != Sql_Query(mmysql_handle,
		"UPDATE `minigame_game` SET `status` = 'pending', `moves` = '%s', `finished_at` = %" PRId64
		" WHERE `id` = '%s' AND `status` = 'open' AND `started_at` <= %" PRId64 " AND `started_at` >= %" PRId64,
		moves.text.c_str(), now, id.c_str(), now - moves.shortest_s, now - MINIGAME_LONGEST_GAME_S)) {
		Sql_ShowDebug(mmysql_handle);
		minigame_send_result(*sd, ticket, MINIGAME_VERDICT_RETRY);
		return;
	}
	minigame_send_result(*sd, ticket, Sql_NumRowsAffected(mmysql_handle) == 1 ? MINIGAME_VERDICT_RECEIVED : MINIGAME_VERDICT_REFUSED);
}

// Une demande hors cadence est tue. Un tableau inconnu rend une page vide.
void clif_parse_moonlight_minigame_board(int32 fd, map_session_data* sd) {
	nullpo_retv(sd);
	if (!minigame_heard(*sd) || !clif_moonlight_throttle_pass(*sd, MOONLIGHT_THROTTLE_MINIGAME_BOARD))
		return;
	const PACKET_CZ_MOONLIGHT_MINIGAME_BOARD* p = reinterpret_cast<const PACKET_CZ_MOONLIGHT_MINIGAME_BOARD*>(RFIFOP(fd, 0));
	const uint8 game = p->game;
	const uint8 board = p->board;
	const uint32 user_id = sd->status.user_id;
	const bool known = game == MINIGAME_ROJEWELED ? board == MINIGAME_BOARD_FREE : (game == MINIGAME_ROGGLE && board <= MINIGAME_BOARD_DAILY);

	PACKET_ZC_MOONLIGHT_MINIGAME_BOARD_entry entries[MINIGAME_BOARD_LINES]{};
	size_t count = 0;
	uint32 own_score = 0, own_rank = 0;
	bool pending = false;
	if (known) {
		const std::string where = minigame_board_where(game, board);
		if (SQL_SUCCESS != Sql_Query(mmysql_handle,
			"SELECT `score`, `player_name` FROM `minigame_game` WHERE %s ORDER BY `score` DESC, `finished_at` ASC LIMIT %u",
			where.c_str(), static_cast<uint32>(MINIGAME_BOARD_LINES))) {
			Sql_ShowDebug(mmysql_handle);
		} else {
			while (count < MINIGAME_BOARD_LINES && SQL_SUCCESS == Sql_NextRow(mmysql_handle)) {
				char* name = nullptr;
				entries[count].score = minigame_column_u32(0);
				Sql_GetData(mmysql_handle, 1, &name, nullptr);
				safestrncpy(entries[count].name, name != nullptr ? name : "", sizeof(entries[count].name));
				++count;
			}
		}
		Sql_FreeResult(mmysql_handle);
		// La place du membre : un de plus que les parties devant la sienne.
		if (SQL_SUCCESS != Sql_Query(mmysql_handle,
			"SELECT `m`.`score`, 1 + (SELECT COUNT(*) FROM `minigame_game` WHERE %s AND (`score` > `m`.`score`"
			" OR (`score` = `m`.`score` AND `finished_at` < `m`.`finished_at`)))"
			" FROM (SELECT `score`, `finished_at` FROM `minigame_game` WHERE %s AND `user_id` = '%u' LIMIT 1) AS `m`",
			where.c_str(), where.c_str(), user_id)) {
			Sql_ShowDebug(mmysql_handle);
		} else if (SQL_SUCCESS == Sql_NextRow(mmysql_handle)) {
			own_score = minigame_column_u32(0);
			own_rank = minigame_column_u32(1);
		}
		Sql_FreeResult(mmysql_handle);
		if (SQL_SUCCESS != Sql_Query(mmysql_handle,
			"SELECT 1 FROM `minigame_game` WHERE `user_id` = '%u' AND `game` = '%s' AND `status` = 'pending' LIMIT 1", user_id, minigame_name(game)))
			Sql_ShowDebug(mmysql_handle);
		else
			pending = SQL_SUCCESS == Sql_NextRow(mmysql_handle);
		Sql_FreeResult(mmysql_handle);
	}

	const size_t len = sizeof(PACKET_ZC_MOONLIGHT_MINIGAME_BOARD) + count * sizeof(PACKET_ZC_MOONLIGHT_MINIGAME_BOARD_entry);
	const int32 out = sd->fd;
	if (!session_isActive(out))
		return;
	WFIFOHEAD(out, len);
	PACKET_ZC_MOONLIGHT_MINIGAME_BOARD* packet = reinterpret_cast<PACKET_ZC_MOONLIGHT_MINIGAME_BOARD*>(WFIFOP(out, 0));
	packet->packetType   = HEADER_ZC_MOONLIGHT_MINIGAME_BOARD;
	packet->packetLength = static_cast<int16>(len);
	packet->game         = game;
	packet->board        = board;
	packet->pending      = pending ? 1 : 0;
	packet->own_score    = own_score;
	packet->own_rank     = own_rank;
	packet->count        = static_cast<uint8>(count);
	memcpy(packet->entries, entries, count * sizeof(entries[0]));
	WFIFOSET(out, len);
}

// Une demande hors cadence est tue, comme une base qui ne répond pas : un carnet
// vide se lirait comme un carnet perdu.
void clif_parse_moonlight_minigame_notebook(int32 fd, map_session_data* sd) {
	nullpo_retv(sd);
	if (!minigame_heard(*sd) || !clif_moonlight_throttle_pass(*sd, MOONLIGHT_THROTTLE_MINIGAME_BOARD))
		return;
	const uint32 user_id = sd->status.user_id;
	uint32 total = 0;
	bool closed = false;
	if (!minigame_count_items(total) || !minigame_import_closed(user_id, closed))
		return;

	if (SQL_SUCCESS != Sql_Query(mmysql_handle,
		"SELECT `item_id` FROM `minigame_revealed` WHERE `user_id` = '%u' ORDER BY `item_id` LIMIT %u", user_id, MINIGAME_NOTEBOOK_MOST)) {
		Sql_ShowDebug(mmysql_handle);
		return;
	}
	std::vector<uint32> items;
	while (items.size() < MINIGAME_NOTEBOOK_MOST && SQL_SUCCESS == Sql_NextRow(mmysql_handle))
		items.push_back(minigame_column_u32(0));
	Sql_FreeResult(mmysql_handle);

	const size_t len = sizeof(PACKET_ZC_MOONLIGHT_MINIGAME_NOTEBOOK) + items.size() * sizeof(uint32);
	const int32 out = sd->fd;
	if (!session_isActive(out))
		return;
	WFIFOHEAD(out, len);
	PACKET_ZC_MOONLIGHT_MINIGAME_NOTEBOOK* packet = reinterpret_cast<PACKET_ZC_MOONLIGHT_MINIGAME_NOTEBOOK*>(WFIFOP(out, 0));
	packet->packetType   = HEADER_ZC_MOONLIGHT_MINIGAME_NOTEBOOK;
	packet->packetLength = static_cast<int16>(len);
	packet->total        = total;
	packet->import_open  = user_id != 0 && total != 0 && !closed ? 1 : 0;
	if (!items.empty())
		memcpy(WFIFOP(out, sizeof(*packet)), items.data(), items.size() * sizeof(uint32));
	WFIFOSET(out, len);
}

void clif_parse_moonlight_minigame_import(int32 fd, map_session_data* sd) {
	nullpo_retv(sd);
	if (!minigame_heard(*sd))
		return;
	const PACKET_CZ_MOONLIGHT_MINIGAME_IMPORT* p = reinterpret_cast<const PACKET_CZ_MOONLIGHT_MINIGAME_IMPORT*>(RFIFOP(fd, 0));
	if (p->packetLength < static_cast<int16>(sizeof(*p)))
		return;
	std::vector<uint32> items;
	const bool readable = minigame_read_items(RFIFOP(fd, sizeof(*p)), static_cast<size_t>(p->packetLength) - sizeof(*p),
		MOONLIGHT_MINIGAME_IMPORT_MOST, items);
	const uint32 first = readable ? items.front() : 0;
	if (!clif_moonlight_throttle_pass(*sd, MOONLIGHT_THROTTLE_MINIGAME_IMPORT)) {
		if (clif_moonlight_throttle_pass(*sd, MOONLIGHT_THROTTLE_MINIGAME_REFUSAL))
			minigame_send_imported(*sd, first, MINIGAME_IMPORT_RETRY);
		return;
	}
	if (!readable || sd->status.user_id == 0) {
		minigame_send_imported(*sd, first, MINIGAME_IMPORT_REFUSED);
		return;
	}
	minigame_send_imported(*sd, first, minigame_import(sd->status.user_id, items, p->last != 0));
}
