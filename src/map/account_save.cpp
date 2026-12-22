// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

// [Stingor] LES DOCUMENTS DU JOUEUR, GARDÉS PAR COMPTE MOONLIGHT (0x0F8F à 0x0F92,
// voir packets_struct.hpp ; dans moonclient, l'ADR 0175 et le cahier du lot 26) :
// le carnet du mode survivors et les réglages du client (e_account_save_document).
//
// 🔴 UN DOCUMENT NE PROUVE RIEN. Le client l'écrit, son code est public, et un
// joueur peut le falsifier. Ce fichier garde des OCTETS et ne les lit jamais :
// aucun objet, point, succès, titre ni rang ne se décide d'après eux. Une
// récompense s'appuie sur une partie prouvée (survivors_reward.cpp).
//
// 🔴 L'IDENTITÉ VIENT DE LA SESSION (`user_id`), jamais d'une trame. Rien n'est
// entendu sans une session vérifiée et chargée. Le numéro de document, lui, vient
// de la trame : il se juge avant toute place prise et toute requête.
//
// L'ÉCRITURE compare la révision et la somme dont le client est parti DANS la
// requête qui écrit : deux sessions, ou deux serveurs de carte, ne s'écrasent
// jamais. Pas de transaction : la connexion se rétablit seule après une coupure,
// et la suite s'exécuterait hors d'elle. Chaque requête se suffit.
//
// Tables : sql-files/moonclient_account_save.sql. Les bornes et les cadences :
// account_save_rules.hpp.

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
#include "account_save_rules.hpp"

namespace {

// Les tailles du contrat, que le client épingle à l'octet.
static_assert(sizeof(PACKET_CZ_MOONLIGHT_ACCOUNT_SAVE_GET) == 9);
static_assert(sizeof(PACKET_ZC_MOONLIGHT_ACCOUNT_SAVE_DATA) == 64);
static_assert(sizeof(PACKET_CZ_MOONLIGHT_ACCOUNT_SAVE_PUT) == 83);
static_assert(sizeof(PACKET_ZC_MOONLIGHT_ACCOUNT_SAVE_VERDICT) == 42);
static_assert(sizeof(PACKET_CZ_MOONLIGHT_ACCOUNT_SAVE_PUT::sha256) == std::tuple_size<t_account_save_sha256>::value);

// ⚠ Valeurs sur le fil : on AJOUTE en fin.
enum e_account_save_answer : uint8 {
	ACCOUNT_SAVE_ANSWER_DATA     = 0,
	ACCOUNT_SAVE_ANSWER_SAME     = 1, ///< la révision que le client connaît : sans octets
	ACCOUNT_SAVE_ANSWER_NONE     = 2, ///< le compte n'a pas ce document
	ACCOUNT_SAVE_ANSWER_UNLINKED = 3,
	ACCOUNT_SAVE_ANSWER_TOO_SOON = 4,
	ACCOUNT_SAVE_ANSWER_DB_DOWN  = 5,
	ACCOUNT_SAVE_ANSWER_UNKNOWN  = 6, ///< document inconnu de ce serveur
};

constexpr int32 ACCOUNT_SAVE_WRITE_EVERY_MS = 250;
constexpr int64 ACCOUNT_SAVE_HISTORY_DAYS   = 14;
constexpr int64 ACCOUNT_SAVE_DAY_S          = 86400;

// L'attente d'un verrou gèlerait tout le serveur de carte. Bornée dans CHAQUE
// requête : une variable de session se perdrait à la reconnexion.
#define ACCOUNT_SAVE_BRIEFLY "SET STATEMENT innodb_lock_wait_timeout=1 FOR "

AccountSaveDesk account_save_desk;
bool account_save_ready = false;

bool account_save_heard(const map_session_data& sd) {
	return account_save_ready && sd.state.client_verified && sd.state.pc_loaded;
}

void account_save_write(const map_session_data& sd, const void* bytes, size_t length) {
	const int32 fd = sd.fd;
	if (!session_isActive(fd))
		return;
	WFIFOHEAD(fd, length);
	memcpy(WFIFOP(fd, 0), bytes, length);
	WFIFOSET(fd, length);
}

void account_save_say(const map_session_data& sd, uint8 document, e_account_save_verdict verdict, uint32 revision, const t_account_save_sha256& sha) {
	PACKET_ZC_MOONLIGHT_ACCOUNT_SAVE_VERDICT packet{};
	packet.packetType   = HEADER_ZC_MOONLIGHT_ACCOUNT_SAVE_VERDICT;
	packet.packetLength = static_cast<int16>(sizeof(packet));
	packet.document     = document;
	packet.verdict      = verdict;
	packet.revision     = revision;
	memcpy(packet.sha256, sha.data(), sha.size());
	account_save_write(sd, &packet, sizeof(packet));
}

PACKET_ZC_MOONLIGHT_ACCOUNT_SAVE_DATA account_save_answer(const map_session_data& sd, uint8 document, e_account_save_answer result) {
	PACKET_ZC_MOONLIGHT_ACCOUNT_SAVE_DATA packet{};
	packet.packetType   = HEADER_ZC_MOONLIGHT_ACCOUNT_SAVE_DATA;
	packet.packetLength = static_cast<int16>(sizeof(packet));
	packet.document     = document;
	packet.result       = result;
	packet.user_id      = sd.status.user_id;
	return packet;
}

void account_save_answer_bare(const map_session_data& sd, uint8 document, e_account_save_answer result) {
	const PACKET_ZC_MOONLIGHT_ACCOUNT_SAVE_DATA packet = account_save_answer(sd, document, result);
	account_save_write(sd, &packet, sizeof(packet));
}

// La chaîne vient de la base : 64 chiffres hexadécimaux, ou faux.
bool account_save_unhex(const char* hex, size_t length, uint8* out, size_t out_length) {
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
e_account_save_verdict account_save_store(const s_account_save_transfer& sent) {
	const s_account_save_head& head = sent.head;
	const std::string base = account_save_hex(head.base_sha.data(), head.base_sha.size());
	const std::string sha  = account_save_hex(head.sha.data(), head.sha.size());
	const int64 now = static_cast<int64>(std::time(nullptr));
	const int64 day = now / ACCOUNT_SAVE_DAY_S;

	if (head.base_revision != 0) {
		// La première version remplacée de chaque jour se garde. Un arrêt après
		// cette ligne laisse une copie de trop, sans effet.
		if (SQL_SUCCESS != Sql_Query(mmysql_handle,
			ACCOUNT_SAVE_BRIEFLY "INSERT IGNORE INTO `account_save_history` (`user_id`, `document`, `day`, `revision`, `format`, `updated_at`, `sha256`, `data`)"
			" SELECT `user_id`, `document`, %" PRId64 ", `revision`, `format`, `updated_at`, `sha256`, `data` FROM `account_save`"
			" WHERE `user_id` = '%u' AND `document` = '%u' AND `revision` = '%u' AND `sha256` = '%s'",
			day, sent.user_id, sent.document, head.base_revision, base.c_str())) {
			Sql_ShowDebug(mmysql_handle);
			return ACCOUNT_SAVE_DB_DOWN;
		}
	}

	// Les octets n'entrent qu'en chiffres hexadécimaux : rien ne s'échappe d'eux.
	std::string query = ACCOUNT_SAVE_BRIEFLY;
	if (head.base_revision == 0) {
		query += "INSERT IGNORE INTO `account_save` (`user_id`, `document`, `revision`, `format`, `updated_at`, `sha256`, `data`) VALUES (";
		query += std::to_string(sent.user_id) + ", " + std::to_string(sent.document) + ", 1, " + std::to_string(head.format) + ", " + std::to_string(now) + ", '" + sha + "', X'";
		query += account_save_hex(sent.bytes.data(), sent.bytes.size()) + "')";
	} else {
		query += "UPDATE `account_save` SET `revision` = `revision` + 1, `format` = " + std::to_string(head.format);
		query += ", `updated_at` = " + std::to_string(now) + ", `sha256` = '" + sha + "', `data` = X'";
		query += account_save_hex(sent.bytes.data(), sent.bytes.size()) + "' WHERE `user_id` = " + std::to_string(sent.user_id) + " AND `document` = " + std::to_string(sent.document);
		query += " AND `revision` = " + std::to_string(head.base_revision) + " AND `sha256` = '" + base + "'";
	}
	// Pas de Sql_ShowDebug : il écrirait le document entier au journal.
	const bool ran = SQL_SUCCESS == Sql_QueryStr(mmysql_handle, query.c_str());

	// Relire dit ce qui est vraiment rangé, même quand la réponse s'est perdue.
	uint32 revision = 0;
	bool ours = false;
	if (SQL_SUCCESS != Sql_Query(mmysql_handle, "SELECT `revision`, `sha256` FROM `account_save` WHERE `user_id` = '%u' AND `document` = '%u'",
		sent.user_id, sent.document)) {
		Sql_ShowDebug(mmysql_handle);
		return ACCOUNT_SAVE_DB_DOWN;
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
			return ACCOUNT_SAVE_CONFLICT;
		ShowError("account_save: le document %u du compte Moonlight %u (%u octets) n'a pas pu s'ecrire, la version precedente reste.\n",
			sent.document, sent.user_id, head.total);
		return ACCOUNT_SAVE_DB_DOWN;
	}
	if (SQL_SUCCESS != Sql_Query(mmysql_handle,
		ACCOUNT_SAVE_BRIEFLY "DELETE FROM `account_save_history` WHERE `user_id` = '%u' AND `document` = '%u' AND `day` < %" PRId64,
		sent.user_id, sent.document, day - ACCOUNT_SAVE_HISTORY_DAYS))
		Sql_ShowDebug(mmysql_handle);
	return ACCOUNT_SAVE_STORED;
}

// UNE écriture par tour, tous comptes confondus : un afflux allonge la file,
// sans arrêter le jeu.
TIMER_FUNC(account_save_turn) {
	account_save_desk.expire(gettick());
	s_account_save_transfer sent;
	if (!account_save_desk.next(sent))
		return 0;
	const e_account_save_verdict verdict = account_save_store(sent);
	const map_session_data* sd = map_id2sd(static_cast<int32>(sent.account_id));
	if (sd != nullptr && sd->status.user_id == sent.user_id && account_save_heard(*sd))
		account_save_say(*sd, sent.document, verdict, verdict == ACCOUNT_SAVE_STORED ? sent.head.base_revision + 1 : 0, sent.head.sha);
	return 0;
}

} // namespace

bool account_save_enabled() {
	return account_save_ready;
}

void clif_parse_moonlight_account_save_get(int32 fd, map_session_data* sd) {
	nullpo_retv(sd);
	if (!account_save_heard(*sd))
		return;
	const PACKET_CZ_MOONLIGHT_ACCOUNT_SAVE_GET* p =
		reinterpret_cast<const PACKET_CZ_MOONLIGHT_ACCOUNT_SAVE_GET*>(RFIFOP(fd, 0));
	const uint32 known = p->revision;
	const uint8 document = p->document;
	if (!account_save_known(document)) {
		account_save_answer_bare(*sd, document, ACCOUNT_SAVE_ANSWER_UNKNOWN);
		return;
	}
	const uint32 user_id = sd->status.user_id;
	if (user_id == 0) {
		account_save_answer_bare(*sd, document, ACCOUNT_SAVE_ANSWER_UNLINKED);
		return;
	}
	if (!account_save_desk.take_get(user_id, document, gettick())) {
		account_save_answer_bare(*sd, document, ACCOUNT_SAVE_ANSWER_TOO_SOON);
		return;
	}
	if (SQL_SUCCESS != Sql_Query(mmysql_handle,
		"SELECT `revision`, `format`, `updated_at`, `sha256`, IF(`revision` = '%u', '', `data`) FROM `account_save` WHERE `user_id` = '%u' AND `document` = '%u'",
		known, user_id, document)) {
		Sql_ShowDebug(mmysql_handle);
		account_save_answer_bare(*sd, document, ACCOUNT_SAVE_ANSWER_DB_DOWN);
		return;
	}
	if (SQL_SUCCESS != Sql_NextRow(mmysql_handle)) {
		Sql_FreeResult(mmysql_handle);
		account_save_answer_bare(*sd, document, ACCOUNT_SAVE_ANSWER_NONE);
		return;
	}
	PACKET_ZC_MOONLIGHT_ACCOUNT_SAVE_DATA head = account_save_answer(*sd, document, ACCOUNT_SAVE_ANSWER_DATA);
	char* data = nullptr;
	size_t length = 0;
	Sql_GetData(mmysql_handle, 0, &data, nullptr); head.revision = static_cast<uint32>(strtoul(data, nullptr, 10));
	Sql_GetData(mmysql_handle, 1, &data, nullptr); head.format = static_cast<uint16>(strtoul(data, nullptr, 10));
	Sql_GetData(mmysql_handle, 2, &data, nullptr); head.updated_at = strtoll(data, nullptr, 10);
	Sql_GetData(mmysql_handle, 3, &data, &length);
	const bool summed = account_save_unhex(data, length, head.sha256, sizeof(head.sha256));
	Sql_GetData(mmysql_handle, 4, &data, &length);
	if (head.revision == known && known != 0) {
		head.result = ACCOUNT_SAVE_ANSWER_SAME;
		account_save_write(*sd, &head, sizeof(head));
	} else if (!summed || data == nullptr || length == 0 || length > ACCOUNT_SAVE_MAX_BYTES) {
		ShowError("account_save: le document %u range du compte Moonlight %u est hors des bornes, il ne part pas.\n", document, user_id);
		account_save_answer_bare(*sd, document, ACCOUNT_SAVE_ANSWER_DB_DOWN);
	} else {
		head.total = static_cast<uint32>(length);
		uint8 frame[sizeof(head) + ACCOUNT_SAVE_CHUNK_BYTES];
		for (size_t offset = 0; offset < length; offset += ACCOUNT_SAVE_CHUNK_BYTES) {
			const size_t chunk = std::min(length - offset, ACCOUNT_SAVE_CHUNK_BYTES);
			head.offset       = static_cast<uint32>(offset);
			head.packetLength = static_cast<int16>(sizeof(head) + chunk);
			memcpy(frame, &head, sizeof(head));
			memcpy(frame + sizeof(head), data + offset, chunk);
			account_save_write(*sd, frame, sizeof(head) + chunk);
		}
	}
	Sql_FreeResult(mmysql_handle);
}

void clif_parse_moonlight_account_save_put(int32 fd, map_session_data* sd) {
	nullpo_retv(sd);
	if (!account_save_heard(*sd))
		return;
	const PACKET_CZ_MOONLIGHT_ACCOUNT_SAVE_PUT* p =
		reinterpret_cast<const PACKET_CZ_MOONLIGHT_ACCOUNT_SAVE_PUT*>(RFIFOP(fd, 0));
	if (p->packetLength < static_cast<int16>(sizeof(*p)))
		return;
	s_account_save_head head;
	head.base_revision = p->base_revision;
	head.format        = p->format;
	head.total         = p->total;
	memcpy(head.base_sha.data(), p->base_sha256, head.base_sha.size());
	memcpy(head.sha.data(), p->sha256, head.sha.size());

	const uint32 user_id = sd->status.user_id;
	if (user_id == 0) {
		if (p->offset == 0)
			account_save_say(*sd, p->document, ACCOUNT_SAVE_UNLINKED, 0, head.sha);
		return;
	}
	const s_account_save_judged judged = account_save_desk.put(user_id, p->document, sd->status.account_id, session[fd]->client_addr, head,
		p->offset, RFIFOP(fd, sizeof(*p)), static_cast<size_t>(p->packetLength) - sizeof(*p), gettick(),
		static_cast<int64>(std::time(nullptr)) / ACCOUNT_SAVE_DAY_S);
	if (judged.step == e_account_save_step::JUDGED)
		account_save_say(*sd, p->document, judged.verdict, 0, head.sha);
}

void account_save_logout(const map_session_data& sd) {
	account_save_desk.drop(sd.status.user_id, sd.status.account_id);
}

void do_init_account_save() {
	constexpr uint32 TABLES = 2;
	uint32 found = 0;
	if (SQL_SUCCESS != Sql_QueryStr(mmysql_handle,
		"SELECT COUNT(*) FROM `information_schema`.`TABLES` WHERE `TABLE_SCHEMA` = DATABASE()"
		" AND `ENGINE` = 'InnoDB' AND `TABLE_NAME` IN ('account_save', 'account_save_history')")) {
		Sql_ShowDebug(mmysql_handle);
	} else if (SQL_SUCCESS == Sql_NextRow(mmysql_handle)) {
		char* data = nullptr;
		Sql_GetData(mmysql_handle, 0, &data, nullptr);
		found = data != nullptr ? static_cast<uint32>(strtoul(data, nullptr, 10)) : 0;
	}
	Sql_FreeResult(mmysql_handle);
	account_save_ready = found == TABLES;
	if (!account_save_ready) {
		ShowWarning("account_save: tables absentes (sql-files/moonclient_account_save.sql), rien n'est garde pour les joueurs.\n");
		return;
	}
	add_timer_func_list(account_save_turn, "account_save_turn");
	add_timer_interval(gettick() + ACCOUNT_SAVE_WRITE_EVERY_MS, account_save_turn, 0, 0, ACCOUNT_SAVE_WRITE_EVERY_MS);
}
