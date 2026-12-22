// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

// [Stingor] LE CARNET SURVIVORS GARDÉ POUR LE JOUEUR (0x0F8F à 0x0F92, voir
// packets_struct.hpp ; le cahier du lot 26 de moonclient).
//
// 🔴 LE CARNET NE PROUVE RIEN. Le client l'écrit, son code est public, et un
// joueur peut le falsifier. Ce fichier garde des OCTETS et ne les lit jamais :
// aucun objet, point, succès, titre ni rang ne se décide d'après eux. Une
// récompense s'appuie sur une partie prouvée (survivors_reward.cpp).
//
// 🔴 L'IDENTITÉ VIENT DE LA SESSION (`user_id`), jamais d'une trame. Rien n'est
// entendu sans une session vérifiée et chargée.
//
// L'ÉCRITURE compare la révision et la somme dont le client est parti DANS la
// requête qui écrit : deux sessions, ou deux serveurs de carte, ne s'écrasent
// jamais. Pas de transaction : la connexion se rétablit seule après une coupure,
// et la suite s'exécuterait hors d'elle. Chaque requête se suffit.
//
// Tables : sql-files/moonclient_survivors_save.sql. Les bornes et les cadences :
// survivors_save_rules.hpp.

#include <algorithm>
#include <cinttypes>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>

#include <common/cbasetypes.hpp>
#include <common/nullpo.hpp>
#include <common/showmsg.hpp>
#include <common/socket.hpp>
#include <common/sql.hpp>
#include <common/timer.hpp>

#include "clif.hpp"
#include "map.hpp" // mmysql_handle, map_id2sd
#include "packets.hpp"
#include "pc.hpp"
#include "survivors_save_rules.hpp"

namespace {

// Les tailles du contrat, que le client épingle à l'octet.
static_assert(sizeof(PACKET_CZ_MOONLIGHT_SURVIVORS_SAVE_GET) == 8);
static_assert(sizeof(PACKET_ZC_MOONLIGHT_SURVIVORS_SAVE_DATA) == 63);
static_assert(sizeof(PACKET_CZ_MOONLIGHT_SURVIVORS_SAVE_PUT) == 82);
static_assert(sizeof(PACKET_ZC_MOONLIGHT_SURVIVORS_SAVE_VERDICT) == 41);
static_assert(sizeof(PACKET_CZ_MOONLIGHT_SURVIVORS_SAVE_PUT::sha256) == std::tuple_size<t_survivors_sha256>::value);

// ⚠ Valeurs sur le fil : on AJOUTE en fin.
enum e_survivors_save_answer : uint8 {
	SURVIVORS_SAVE_ANSWER_DATA     = 0,
	SURVIVORS_SAVE_ANSWER_SAME     = 1, ///< la révision que le client connaît : sans octets
	SURVIVORS_SAVE_ANSWER_NONE     = 2, ///< le compte n'a pas de carnet
	SURVIVORS_SAVE_ANSWER_UNLINKED = 3,
	SURVIVORS_SAVE_ANSWER_TOO_SOON = 4,
	SURVIVORS_SAVE_ANSWER_DB_DOWN  = 5,
};

constexpr int32 SURVIVORS_SAVE_WRITE_EVERY_MS = 250;
constexpr int64 SURVIVORS_SAVE_HISTORY_DAYS   = 14;
constexpr int64 SURVIVORS_SAVE_DAY_S          = 86400;

// L'attente d'un verrou gèlerait tout le serveur de carte. Bornée dans CHAQUE
// requête : une variable de session se perdrait à la reconnexion.
#define SURVIVORS_SAVE_BRIEFLY "SET STATEMENT innodb_lock_wait_timeout=1 FOR "

SurvivorsSaveDesk survivors_save_desk;
bool survivors_save_ready = false;

bool survivors_save_heard(const map_session_data& sd) {
	return survivors_save_ready && sd.state.client_verified && sd.state.pc_loaded;
}

void survivors_save_write(const map_session_data& sd, const void* bytes, size_t length) {
	const int32 fd = sd.fd;
	if (!session_isActive(fd))
		return;
	WFIFOHEAD(fd, length);
	memcpy(WFIFOP(fd, 0), bytes, length);
	WFIFOSET(fd, length);
}

void survivors_save_say(const map_session_data& sd, e_survivors_save_verdict verdict, uint32 revision, const t_survivors_sha256& sha) {
	PACKET_ZC_MOONLIGHT_SURVIVORS_SAVE_VERDICT packet{};
	packet.packetType   = HEADER_ZC_MOONLIGHT_SURVIVORS_SAVE_VERDICT;
	packet.packetLength = static_cast<int16>(sizeof(packet));
	packet.verdict      = verdict;
	packet.revision     = revision;
	memcpy(packet.sha256, sha.data(), sha.size());
	survivors_save_write(sd, &packet, sizeof(packet));
}

PACKET_ZC_MOONLIGHT_SURVIVORS_SAVE_DATA survivors_save_answer(const map_session_data& sd, e_survivors_save_answer result) {
	PACKET_ZC_MOONLIGHT_SURVIVORS_SAVE_DATA packet{};
	packet.packetType   = HEADER_ZC_MOONLIGHT_SURVIVORS_SAVE_DATA;
	packet.packetLength = static_cast<int16>(sizeof(packet));
	packet.result       = result;
	packet.user_id      = sd.status.user_id;
	return packet;
}

void survivors_save_answer_bare(const map_session_data& sd, e_survivors_save_answer result) {
	const PACKET_ZC_MOONLIGHT_SURVIVORS_SAVE_DATA packet = survivors_save_answer(sd, result);
	survivors_save_write(sd, &packet, sizeof(packet));
}

// La chaîne vient de la base : 64 chiffres hexadécimaux, ou faux.
bool survivors_save_unhex(const char* hex, size_t length, uint8* out, size_t out_length) {
	if (hex == nullptr || length != out_length * 2)
		return false;
	const auto digit = [](char c) -> int32 {
		if (c >= '0' && c <= '9') return c - '0';
		if (c >= 'a' && c <= 'f') return c - 'a' + 10;
		return -1;
	};
	for (size_t i = 0; i < out_length; ++i) {
		const int32 high = digit(hex[i * 2]);
		const int32 low  = digit(hex[i * 2 + 1]);
		if (high < 0 || low < 0)
			return false;
		out[i] = static_cast<uint8>(high << 4 | low);
	}
	return true;
}

// Écrit un envoi entier. Une panne laisse la version en place, entière.
e_survivors_save_verdict survivors_save_store(const s_survivors_save_transfer& sent) {
	const s_survivors_save_head& head = sent.head;
	const std::string base = survivors_hex(head.base_sha.data(), head.base_sha.size());
	const std::string sha  = survivors_hex(head.sha.data(), head.sha.size());
	const int64 now = static_cast<int64>(std::time(nullptr));
	const int64 day = now / SURVIVORS_SAVE_DAY_S;

	if (head.base_revision != 0) {
		// La première version remplacée de chaque jour se garde. Un arrêt après
		// cette ligne laisse une copie de trop, sans effet.
		if (SQL_SUCCESS != Sql_Query(mmysql_handle,
			SURVIVORS_SAVE_BRIEFLY "INSERT IGNORE INTO `survivors_save_history` (`user_id`, `day`, `revision`, `format`, `updated_at`, `sha256`, `data`)"
			" SELECT `user_id`, %" PRId64 ", `revision`, `format`, `updated_at`, `sha256`, `data` FROM `survivors_save`"
			" WHERE `user_id` = '%u' AND `revision` = '%u' AND `sha256` = '%s'",
			day, sent.user_id, head.base_revision, base.c_str())) {
			Sql_ShowDebug(mmysql_handle);
			return SURVIVORS_SAVE_DB_DOWN;
		}
	}

	// Les octets n'entrent qu'en chiffres hexadécimaux : rien ne s'échappe d'eux.
	std::string query = SURVIVORS_SAVE_BRIEFLY;
	if (head.base_revision == 0) {
		query += "INSERT IGNORE INTO `survivors_save` (`user_id`, `revision`, `format`, `updated_at`, `sha256`, `data`) VALUES (";
		query += std::to_string(sent.user_id) + ", 1, " + std::to_string(head.format) + ", " + std::to_string(now) + ", '" + sha + "', X'";
		query += survivors_hex(sent.bytes.data(), sent.bytes.size()) + "')";
	} else {
		query += "UPDATE `survivors_save` SET `revision` = `revision` + 1, `format` = " + std::to_string(head.format);
		query += ", `updated_at` = " + std::to_string(now) + ", `sha256` = '" + sha + "', `data` = X'";
		query += survivors_hex(sent.bytes.data(), sent.bytes.size()) + "' WHERE `user_id` = " + std::to_string(sent.user_id);
		query += " AND `revision` = " + std::to_string(head.base_revision) + " AND `sha256` = '" + base + "'";
	}
	// Pas de Sql_ShowDebug : il écrirait le carnet entier au journal.
	const bool ran = SQL_SUCCESS == Sql_QueryStr(mmysql_handle, query.c_str());

	// Relire dit ce qui est vraiment rangé, même quand la réponse s'est perdue.
	uint32 revision = 0;
	bool ours = false;
	if (SQL_SUCCESS != Sql_Query(mmysql_handle, "SELECT `revision`, `sha256` FROM `survivors_save` WHERE `user_id` = '%u'", sent.user_id)) {
		Sql_ShowDebug(mmysql_handle);
		return SURVIVORS_SAVE_DB_DOWN;
	}
	if (SQL_SUCCESS == Sql_NextRow(mmysql_handle)) {
		char* data = nullptr;
		size_t length = 0;
		Sql_GetData(mmysql_handle, 0, &data, nullptr);
		revision = data != nullptr ? static_cast<uint32>(strtoul(data, nullptr, 10)) : 0;
		Sql_GetData(mmysql_handle, 1, &data, &length);
		ours = data != nullptr && sha == std::string(data, length);
	}
	Sql_FreeResult(mmysql_handle);
	if (!ours || revision != head.base_revision + 1) {
		if (ran)
			return SURVIVORS_SAVE_CONFLICT;
		ShowError("survivors: le carnet du compte Moonlight %u (%u octets) n'a pas pu s'ecrire, la version precedente reste.\n",
			sent.user_id, head.total);
		return SURVIVORS_SAVE_DB_DOWN;
	}
	if (SQL_SUCCESS != Sql_Query(mmysql_handle,
		SURVIVORS_SAVE_BRIEFLY "DELETE FROM `survivors_save_history` WHERE `user_id` = '%u' AND `day` < %" PRId64,
		sent.user_id, day - SURVIVORS_SAVE_HISTORY_DAYS))
		Sql_ShowDebug(mmysql_handle);
	return SURVIVORS_SAVE_STORED;
}

// UNE écriture par tour, tous comptes confondus : un afflux allonge la file,
// sans arrêter le jeu.
TIMER_FUNC(survivors_save_turn) {
	survivors_save_desk.expire(gettick());
	s_survivors_save_transfer sent;
	if (!survivors_save_desk.next(sent))
		return 0;
	const e_survivors_save_verdict verdict = survivors_save_store(sent);
	const map_session_data* sd = map_id2sd(static_cast<int32>(sent.account_id));
	if (sd != nullptr && sd->status.user_id == sent.user_id && survivors_save_heard(*sd))
		survivors_save_say(*sd, verdict, verdict == SURVIVORS_SAVE_STORED ? sent.head.base_revision + 1 : 0, sent.head.sha);
	return 0;
}

} // namespace

bool survivors_save_enabled() {
	return survivors_save_ready;
}

void clif_parse_moonlight_survivors_save_get(int32 fd, map_session_data* sd) {
	nullpo_retv(sd);
	if (!survivors_save_heard(*sd))
		return;
	const uint32 known = reinterpret_cast<const PACKET_CZ_MOONLIGHT_SURVIVORS_SAVE_GET*>(RFIFOP(fd, 0))->revision;
	const uint32 user_id = sd->status.user_id;
	if (user_id == 0) {
		survivors_save_answer_bare(*sd, SURVIVORS_SAVE_ANSWER_UNLINKED);
		return;
	}
	if (!survivors_save_desk.take_get(user_id, gettick())) {
		survivors_save_answer_bare(*sd, SURVIVORS_SAVE_ANSWER_TOO_SOON);
		return;
	}
	if (SQL_SUCCESS != Sql_Query(mmysql_handle,
		"SELECT `revision`, `format`, `updated_at`, `sha256`, IF(`revision` = '%u', '', `data`) FROM `survivors_save` WHERE `user_id` = '%u'",
		known, user_id)) {
		Sql_ShowDebug(mmysql_handle);
		survivors_save_answer_bare(*sd, SURVIVORS_SAVE_ANSWER_DB_DOWN);
		return;
	}
	if (SQL_SUCCESS != Sql_NextRow(mmysql_handle)) {
		Sql_FreeResult(mmysql_handle);
		survivors_save_answer_bare(*sd, SURVIVORS_SAVE_ANSWER_NONE);
		return;
	}
	PACKET_ZC_MOONLIGHT_SURVIVORS_SAVE_DATA head = survivors_save_answer(*sd, SURVIVORS_SAVE_ANSWER_DATA);
	char* data = nullptr;
	size_t length = 0;
	Sql_GetData(mmysql_handle, 0, &data, nullptr); head.revision = static_cast<uint32>(strtoul(data, nullptr, 10));
	Sql_GetData(mmysql_handle, 1, &data, nullptr); head.format = static_cast<uint16>(strtoul(data, nullptr, 10));
	Sql_GetData(mmysql_handle, 2, &data, nullptr); head.updated_at = strtoll(data, nullptr, 10);
	Sql_GetData(mmysql_handle, 3, &data, &length);
	const bool summed = survivors_save_unhex(data, length, head.sha256, sizeof(head.sha256));
	Sql_GetData(mmysql_handle, 4, &data, &length);
	if (head.revision == known && known != 0) {
		head.result = SURVIVORS_SAVE_ANSWER_SAME;
		survivors_save_write(*sd, &head, sizeof(head));
	} else if (!summed || data == nullptr || length == 0 || length > SURVIVORS_SAVE_MAX_BYTES) {
		ShowError("survivors: le carnet range du compte Moonlight %u est hors des bornes, il ne part pas.\n", user_id);
		survivors_save_answer_bare(*sd, SURVIVORS_SAVE_ANSWER_DB_DOWN);
	} else {
		head.total = static_cast<uint32>(length);
		uint8 frame[sizeof(head) + SURVIVORS_SAVE_CHUNK_BYTES];
		for (size_t offset = 0; offset < length; offset += SURVIVORS_SAVE_CHUNK_BYTES) {
			const size_t chunk = std::min(length - offset, SURVIVORS_SAVE_CHUNK_BYTES);
			head.offset       = static_cast<uint32>(offset);
			head.packetLength = static_cast<int16>(sizeof(head) + chunk);
			memcpy(frame, &head, sizeof(head));
			memcpy(frame + sizeof(head), data + offset, chunk);
			survivors_save_write(*sd, frame, sizeof(head) + chunk);
		}
	}
	Sql_FreeResult(mmysql_handle);
}

void clif_parse_moonlight_survivors_save_put(int32 fd, map_session_data* sd) {
	nullpo_retv(sd);
	if (!survivors_save_heard(*sd))
		return;
	const PACKET_CZ_MOONLIGHT_SURVIVORS_SAVE_PUT* p =
		reinterpret_cast<const PACKET_CZ_MOONLIGHT_SURVIVORS_SAVE_PUT*>(RFIFOP(fd, 0));
	if (p->packetLength < static_cast<int16>(sizeof(*p)))
		return;
	s_survivors_save_head head;
	head.base_revision = p->base_revision;
	head.format        = p->format;
	head.total         = p->total;
	memcpy(head.base_sha.data(), p->base_sha256, head.base_sha.size());
	memcpy(head.sha.data(), p->sha256, head.sha.size());

	const uint32 user_id = sd->status.user_id;
	if (user_id == 0) {
		if (p->offset == 0)
			survivors_save_say(*sd, SURVIVORS_SAVE_UNLINKED, 0, head.sha);
		return;
	}
	const s_survivors_save_judged judged = survivors_save_desk.put(user_id, sd->status.account_id, session[fd]->client_addr, head,
		p->offset, RFIFOP(fd, sizeof(*p)), static_cast<size_t>(p->packetLength) - sizeof(*p), gettick(),
		static_cast<int64>(std::time(nullptr)) / SURVIVORS_SAVE_DAY_S);
	if (judged.step == e_survivors_save_step::JUDGED)
		survivors_save_say(*sd, judged.verdict, 0, head.sha);
}

void survivors_save_logout(const map_session_data& sd) {
	survivors_save_desk.drop(sd.status.user_id, sd.status.account_id);
}

void do_init_survivors_save() {
	constexpr uint32 TABLES = 2;
	uint32 found = 0;
	if (SQL_SUCCESS != Sql_QueryStr(mmysql_handle,
		"SELECT COUNT(*) FROM `information_schema`.`TABLES` WHERE `TABLE_SCHEMA` = DATABASE()"
		" AND `ENGINE` = 'InnoDB' AND `TABLE_NAME` IN ('survivors_save', 'survivors_save_history')")) {
		Sql_ShowDebug(mmysql_handle);
	} else if (SQL_SUCCESS == Sql_NextRow(mmysql_handle)) {
		char* data = nullptr;
		Sql_GetData(mmysql_handle, 0, &data, nullptr);
		found = data != nullptr ? static_cast<uint32>(strtoul(data, nullptr, 10)) : 0;
	}
	Sql_FreeResult(mmysql_handle);
	survivors_save_ready = found == TABLES;
	if (!survivors_save_ready) {
		ShowWarning("survivors: tables du carnet absentes (sql-files/moonclient_survivors_save.sql), il n'est pas servi.\n");
		return;
	}
	add_timer_func_list(survivors_save_turn, "survivors_save_turn");
	add_timer_interval(gettick() + SURVIVORS_SAVE_WRITE_EVERY_MS, survivors_save_turn, 0, 0, SURVIVORS_SAVE_WRITE_EVERY_MS);
}
