// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

// [Stingor] LES POINTS D'EVENT DU MODE SURVIVORS de moonclient : le VERSEMENT.
// Le cahier des récompenses de moonclient (docs/survivors/recompenses.md,
// section 8) en tient le dessin.
//
// La file de vérification (tools/survivors_verify_queue.py) CRÉE les lignes de
// `survivors_reward` : une par partie classée prouvée, une par compte Moonlight
// à la clôture du défi de la semaine. Elle seule fixe les montants et tient le
// plafond. Ce fichier ne calcule rien : il verse une ligne au compte de jeu
// qu'elle désigne, quand ce compte a un personnage en jeu, et la marque versée.
//
// Le registre du compte (#KAFRAPOINTS) est tenu en mémoire par ce serveur :
// une écriture en base pendant que le joueur est en ligne serait effacée par la
// sauvegarde suivante. C'est pourquoi la file n'écrit jamais les points.
//
// L'ORDRE D'UN VERSEMENT : la ligne est marquée d'abord, sous condition qu'elle
// ne le soit pas ; les points partent ensuite, et le registre est envoyé tout
// de suite au serveur de personnages. Une panne entre les deux perd la
// récompense, elle ne la double jamais. La ligne `ShowStatus` qui suit chaque
// versement, avec son `reward_id`, est la trace qui permet de réparer à la main.
//
// QUAND : au premier chargement de carte d'une connexion (le client écoute, le
// message n'est pas perdu), et sur un minuteur, pour les lignes créées pendant
// que le joueur est en ligne. Un compte en ligne qui ne peut pas recevoir
// (boutique ouverte, carte en chargement) est retenu et relu au tour suivant.

#include <cinttypes>
#include <cstdlib> // strtoull
#include <ctime>
#include <unordered_set>
#include <vector>

#include <common/cbasetypes.hpp>
#include <common/mmo.hpp>
#include <common/showmsg.hpp>
#include <common/sql.hpp>
#include <common/strlib.hpp>
#include <common/timer.hpp>

#include "clif.hpp"
#include "intif.hpp"
#include "log.hpp"
#include "map.hpp" // mmysql_handle, map_id2sd
#include "pc.hpp"

namespace {

// Les genres de `survivors_reward.kind`, ceux de tools/survivors_rewards.py.
enum e_survivors_reward_kind : uint8 {
	SURVIVORS_REWARD_RANKED          = 1,
	SURVIVORS_REWARD_CHALLENGE_PLACE = 2,
	SURVIVORS_REWARD_CHALLENGE_PLAYED = 3,
};

constexpr t_tick SURVIVORS_REWARD_SCAN_EVERY_MS = 60 * 1000;
// Les lignes lues par tour de minuteur ; le reste passe au tour suivant.
constexpr uint32 SURVIVORS_REWARD_SCAN_MOST_ROWS = 200;
// Les lignes lues pour un compte à la fois.
constexpr uint32 SURVIVORS_REWARD_ACCOUNT_MOST_ROWS = 50;
constexpr uint32 SURVIVORS_WEEK_FACTOR = 100;

struct s_survivors_reward {
	uint64 reward_id = 0;
	uint32 account_id = 0;
	uint8 kind = 0;
	uint32 week = 0;
	uint32 place = 0;
	int32 points = 0;
};

// Le plus grand `reward_id` que le minuteur a déjà lu. Il part de 0 : le premier
// tour relit toute la file d'attente une fois.
uint64 survivors_reward_cursor = 0;
// Les comptes en ligne qui avaient une ligne à recevoir sans pouvoir la recevoir.
std::unordered_set<uint32> survivors_reward_retained;

int64 survivors_reward_now_utc() {
	return static_cast<int64>(std::time(nullptr));
}

// Une session qui ne recevra jamais tant qu'elle dure : un spectateur, ou un
// vendeur resté sans client. Elle n'est pas retenue.
bool survivors_reward_never_receives(const map_session_data& sd) {
	return sd.state.spectator || sd.state.autotrade;
}

// Un personnage peut recevoir : ses variables sont chargées (sans elles,
// pc_getcash avancerait le compteur sans écrire le registre), sa carte est
// chargée, sauf quand `loading_done` dit qu'elle vient de l'être (le message
// partirait pendant l'écran de chargement), et sa boutique est fermée (elle
// afficherait un solde périmé).
bool survivors_reward_can_receive(const map_session_data& sd, bool loading_done) {
	const bool map_loaded = loading_done || (!sd.state.connect_new && !sd.state.changemap);
	return !survivors_reward_never_receives(sd) && sd.vars_ok && sd.state.active
		&& map_loaded && !sd.state.cashshop_open;
}

void survivors_reward_tell(map_session_data& sd, const s_survivors_reward& reward) {
	char message[CHAT_SIZE_MAX];
	const uint32 week_number = reward.week % SURVIVORS_WEEK_FACTOR;
	switch (reward.kind) {
	case SURVIVORS_REWARD_RANKED:
		safesnprintf(message, sizeof(message),
			"Survivors : partie v\xe9rifi\xe9" "e, +%d point(s) d'event. Total : %d.",
			reward.points, sd.kafraPoints);
		break;
	case SURVIVORS_REWARD_CHALLENGE_PLACE:
		safesnprintf(message, sizeof(message),
			"Survivors : d\xe9" "fi de la semaine %u, %u%s place, +%d point(s) d'event. Total : %d.",
			week_number, reward.place, reward.place == 1 ? "re" : "e", reward.points, sd.kafraPoints);
		break;
	default:
		safesnprintf(message, sizeof(message),
			"Survivors : d\xe9" "fi de la semaine %u jou\xe9, +%d point(s) d'event. Total : %d.",
			week_number, reward.points, sd.kafraPoints);
		break;
	}
	clif_messagecolor(&sd, color_table[COLOR_LIGHT_GREEN], message, false, SELF);
}

// Verse une ligne à `sd`, si personne ne l'a versée avant. Faux si la base n'a
// pas répondu : la ligne reste alors à verser.
bool survivors_reward_grant(map_session_data& sd, const s_survivors_reward& reward) {
	if (SQL_ERROR == Sql_Query(mmysql_handle,
		"UPDATE `survivors_reward` SET `granted_at` = %" PRId64 ", `granted_char_id` = '%u'"
		" WHERE `reward_id` = %" PRIu64 " AND `granted_at` = 0",
		survivors_reward_now_utc(), sd.status.char_id, reward.reward_id)) {
		Sql_ShowDebug(mmysql_handle);
		return false;
	}
	if (Sql_NumRowsAffected(mmysql_handle) != 1)
		return true;  // déjà versée

	if (pc_getcash(&sd, 0, reward.points, LOG_TYPE_OTHER) <= 0) {
		ShowError("survivors_reward: la recompense %" PRIu64 " (%d point(s) d'event) est marquee versee"
			" sans etre creditee au compte %u.\n", reward.reward_id, reward.points, sd.status.account_id);
		return true;
	}
	intif_saveregistry(&sd);
	ShowStatus("Survivors : recompense %" PRIu64 " versee, %d point(s) d'event au compte %u"
		" (personnage %u, genre %u, semaine %u).\n", reward.reward_id, reward.points,
		sd.status.account_id, sd.status.char_id, static_cast<uint32>(reward.kind), reward.week);
	survivors_reward_tell(sd, reward);
	return true;
}

// Lit les lignes de la requête `query` (colonnes de s_survivors_reward, dans
// l'ordre). Faux si la base n'a pas répondu.
bool survivors_reward_read(const char* query, std::vector<s_survivors_reward>& rows) {
	if (SQL_ERROR == Sql_QueryStr(mmysql_handle, query)) {
		Sql_ShowDebug(mmysql_handle);
		return false;
	}
	while (SQL_SUCCESS == Sql_NextRow(mmysql_handle)) {
		char* field = nullptr;
		s_survivors_reward row;
		Sql_GetData(mmysql_handle, 0, &field, nullptr); row.reward_id = strtoull(field, nullptr, 10);
		Sql_GetData(mmysql_handle, 1, &field, nullptr); row.account_id = static_cast<uint32>(strtoul(field, nullptr, 10));
		Sql_GetData(mmysql_handle, 2, &field, nullptr); row.kind = static_cast<uint8>(strtoul(field, nullptr, 10));
		Sql_GetData(mmysql_handle, 3, &field, nullptr); row.week = static_cast<uint32>(strtoul(field, nullptr, 10));
		Sql_GetData(mmysql_handle, 4, &field, nullptr); row.place = static_cast<uint32>(strtoul(field, nullptr, 10));
		Sql_GetData(mmysql_handle, 5, &field, nullptr); row.points = static_cast<int32>(strtol(field, nullptr, 10));
		rows.push_back(row);
	}
	Sql_FreeResult(mmysql_handle);
	return true;
}

#define SURVIVORS_REWARD_COLUMNS "`reward_id`, `account_id`, `kind`, `week`, `place`, `points`"

// Verse à `sd` les lignes de son compte de jeu qui attendent. Faux si `sd` ne
// peut pas recevoir maintenant, si la base n'a pas répondu, ou s'il reste des
// lignes au-delà de celles lues : le compte est alors retenu pour le tour
// suivant, le curseur ayant pu les dépasser.
bool survivors_reward_deliver_account(map_session_data& sd, bool loading_done) {
	if (!survivors_reward_can_receive(sd, loading_done))
		return false;
	char query[256];
	safesnprintf(query, sizeof(query),
		"SELECT " SURVIVORS_REWARD_COLUMNS " FROM `survivors_reward`"
		" WHERE `granted_at` = 0 AND `account_id` = '%u' ORDER BY `reward_id` LIMIT %u",
		sd.status.account_id, SURVIVORS_REWARD_ACCOUNT_MOST_ROWS);
	std::vector<s_survivors_reward> rows;
	if (!survivors_reward_read(query, rows))
		return false;
	for (const s_survivors_reward& reward : rows) {
		if (!survivors_reward_grant(sd, reward))
			return false;
	}
	return rows.size() < SURVIVORS_REWARD_ACCOUNT_MOST_ROWS;
}

TIMER_FUNC(survivors_reward_scan) {
	// Les comptes retenus au tour précédent, relus par leur compte : le curseur a
	// pu dépasser leur ligne. Un compte parti attend sa prochaine connexion.
	std::vector<uint32> retained(survivors_reward_retained.begin(), survivors_reward_retained.end());
	survivors_reward_retained.clear();
	for (uint32 account_id : retained) {
		map_session_data* sd = map_id2sd(static_cast<int32>(account_id));
		if (sd != nullptr && !survivors_reward_never_receives(*sd)
		&&  !survivors_reward_deliver_account(*sd, false))
			survivors_reward_retained.insert(account_id);
	}

	char query[256];
	safesnprintf(query, sizeof(query),
		"SELECT " SURVIVORS_REWARD_COLUMNS " FROM `survivors_reward`"
		" WHERE `granted_at` = 0 AND `reward_id` > %" PRIu64 " ORDER BY `reward_id` LIMIT %u",
		survivors_reward_cursor, SURVIVORS_REWARD_SCAN_MOST_ROWS);
	std::vector<s_survivors_reward> rows;
	if (!survivors_reward_read(query, rows))
		return 0;
	for (const s_survivors_reward& reward : rows) {
		survivors_reward_cursor = reward.reward_id;
		map_session_data* sd = map_id2sd(static_cast<int32>(reward.account_id));
		if (sd == nullptr || survivors_reward_never_receives(*sd))
			continue;  // versée à la prochaine connexion de son compte
		if (!survivors_reward_can_receive(*sd, false) || survivors_reward_retained.count(reward.account_id) != 0) {
			survivors_reward_retained.insert(reward.account_id);
			continue;
		}
		if (!survivors_reward_grant(*sd, reward))
			survivors_reward_retained.insert(reward.account_id);
	}
	return 0;
}

} // namespace

void survivors_reward_loaded(map_session_data& sd) {
	// Appelé au premier chargement de carte d'une connexion, juste avant que
	// `connect_new` ne retombe : le client écoute.
	if (!survivors_reward_never_receives(sd) && !survivors_reward_deliver_account(sd, true))
		survivors_reward_retained.insert(sd.status.account_id);
}

void do_init_survivors_reward() {
	add_timer_func_list(survivors_reward_scan, "survivors_reward_scan");
	add_timer_interval(gettick() + SURVIVORS_REWARD_SCAN_EVERY_MS, survivors_reward_scan, 0, 0,
		SURVIVORS_REWARD_SCAN_EVERY_MS);
}
