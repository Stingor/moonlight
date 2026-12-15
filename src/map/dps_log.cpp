// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

// [Stingor] LE RELEVÉ DU DPS DES JOUEURS, pour comparer les classes entre elles.
// La table et la façon de la lire sont décrites dans sql-files/dpslog.sql.
//
// Chaque coup qu'un personnage, ou l'un de ses compagnons, porte à un monstre
// passe par battle_damage, qui appelle dps_log_damage. Les coups s'ajoutent au
// COMBAT EN COURS du personnage, tenu en mémoire. Un minuteur ferme les combats
// restés sans coup pendant DPS_LOG_COMBAT_IDLE_MS et les écrit d'une seule
// requête : une ligne par combat, jamais par coup, sans quoi un Storm Gust
// écrirait des centaines de lignes par seconde.
//
// Un combat se ferme aussi quand son personnage change de carte ou de classe :
// la ligne ne mêle jamais deux cartes ni deux classes.
//
// Une panne de la base perd les combats de ce tour, elle ne bloque rien.

#include <algorithm>
#include <cinttypes>
#include <ctime>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <common/cbasetypes.hpp>
#include <common/mmo.hpp>
#include <common/showmsg.hpp>
#include <common/sql.hpp>
#include <common/strlib.hpp>
#include <common/timer.hpp>

#include "battle.hpp" // battle_get_master
#include "log.hpp"
#include "map.hpp"    // logmysql_handle
#include "mob.hpp"
#include "pc.hpp"

namespace {

// Le silence au bout duquel un combat est fini : celui du compteur de moonclient.
constexpr t_tick DPS_LOG_COMBAT_IDLE_MS = 5 * 1000;
constexpr t_tick DPS_LOG_SCAN_EVERY_MS = 1000;
// Les combats écrits par requête ; le reste part dans la requête suivante.
constexpr size_t DPS_LOG_ROWS_PER_QUERY = 100;
// Au-delà, les monstres distincts d'un combat ne sont plus comptés un à un :
// le nombre s'arrête là, la mémoire aussi.
constexpr size_t DPS_LOG_MOST_TRACKED_TARGETS = 1000;

struct s_dps_segment {
	uint32 char_id = 0;
	uint32 account_id = 0;
	uint16 job_id = 0;
	uint32 base_level = 0;
	uint32 job_level = 0;
	uint16 map_index = 0;
	// Relevé à l'ouverture : la carte d'une instance peut être détruite avant que
	// le combat soit écrit, et son index n'a alors plus de nom.
	std::string map_name;
	bool in_party = false;
	time_t started_at_utc = 0;
	t_tick first_hit_tick = 0;
	t_tick last_hit_tick = 0;
	int64 damage = 0;
	int64 hp_removed = 0;
	int64 companion_damage = 0;
	uint32 hits = 0;
	bool hit_mvp = false;
	std::unordered_set<int32> target_block_ids;
	// Les PV ôtés, par monstre ; les dégâts annoncés, par compétence (0 : l'attaque normale).
	std::unordered_map<uint32, int64> hp_removed_by_mob_id;
	std::unordered_map<uint16, int64> damage_by_skill_id;
};

// Les combats en cours, par char_id.
std::unordered_map<uint32, s_dps_segment> dps_log_open_segments;

bool dps_log_enabled() {
	return log_config.dps && log_config.sql_logs && logmysql_handle != nullptr;
}

template <typename Key>
Key dps_log_largest_key(const std::unordered_map<Key, int64>& amounts, int64& largest) {
	Key key = 0;
	largest = 0;
	for (const auto& [candidate, amount] : amounts) {
		// À égalité, la plus petite clé : la ligne ne dépend pas de l'ordre du hachage.
		if (amount > largest || (amount == largest && candidate < key)) {
			key = candidate;
			largest = amount;
		}
	}
	return key;
}

// Ajoute à `buf` le tuple d'un combat, colonnes de DPS_LOG_COLUMNS.
void dps_log_append_row(StringBuf& buf, const s_dps_segment& segment) {
	int64 main_mob_hp_removed = 0;
	const uint32 main_mob_id = dps_log_largest_key(segment.hp_removed_by_mob_id, main_mob_hp_removed);
	int64 top_skill_damage = 0;
	const uint16 top_skill_id = dps_log_largest_key(segment.damage_by_skill_id, top_skill_damage);
	const t_tick duration_ms = std::max<t_tick>(0, DIFF_TICK(segment.last_hit_tick, segment.first_hit_tick));

	StringBuf_Printf(&buf,
		"(FROM_UNIXTIME(%" PRId64 "), %" PRId64 ", %u, %u, %u, %u, %u, '%s', %u, %" PRId64 ", %" PRId64 ", %" PRId64
		", %u, %u, %u, %u, %u, %" PRId64 ")",
		static_cast<int64>(segment.started_at_utc), static_cast<int64>(duration_ms), segment.char_id,
		segment.account_id, static_cast<uint32>(segment.job_id), segment.base_level, segment.job_level,
		segment.map_name.c_str(), segment.in_party ? 1u : 0u, segment.damage, segment.hp_removed,
		segment.companion_damage, segment.hits, static_cast<uint32>(segment.target_block_ids.size()),
		main_mob_id, segment.hit_mvp ? 1u : 0u, static_cast<uint32>(top_skill_id),
		top_skill_damage);
}

#define DPS_LOG_COLUMNS "`start_time`, `duration_ms`, `char_id`, `account_id`, `class`, `base_level`," \
	" `job_level`, `map`, `party`, `damage`, `hp_removed`, `companion_damage`, `hits`, `targets`," \
	" `main_mob_id`, `mvp`, `top_skill_id`, `top_skill_damage`"

void dps_log_write(const std::vector<s_dps_segment>& closed) {
	for (size_t first = 0; first < closed.size(); first += DPS_LOG_ROWS_PER_QUERY) {
		const size_t last = std::min(closed.size(), first + DPS_LOG_ROWS_PER_QUERY);
		StringBuf buf;
		StringBuf_Init(&buf);
		StringBuf_Printf(&buf, "INSERT INTO `%s` (" DPS_LOG_COLUMNS ") VALUES ", log_config.log_dps);
		for (size_t i = first; i < last; ++i) {
			if (i != first)
				StringBuf_AppendStr(&buf, ", ");
			dps_log_append_row(buf, closed[i]);
		}
		if (SQL_ERROR == Sql_QueryStr(logmysql_handle, StringBuf_Value(&buf)))
			Sql_ShowDebug(logmysql_handle);
	}
}

// Ferme les combats que `should_close` désigne et les écrit.
template <typename Predicate>
void dps_log_close(Predicate should_close) {
	std::vector<s_dps_segment> closed;
	for (auto it = dps_log_open_segments.begin(); it != dps_log_open_segments.end();) {
		if (should_close(it->second)) {
			closed.push_back(std::move(it->second));
			it = dps_log_open_segments.erase(it);
		} else {
			++it;
		}
	}
	if (!closed.empty() && dps_log_enabled())
		dps_log_write(closed);
}

void dps_log_open(s_dps_segment& segment, const map_session_data& sd, t_tick now) {
	segment = s_dps_segment();
	segment.char_id = sd.status.char_id;
	segment.account_id = sd.status.account_id;
	segment.job_id = static_cast<uint16>(sd.status.class_);
	segment.base_level = sd.status.base_level;
	segment.job_level = sd.status.job_level;
	segment.map_index = sd.mapindex;
	segment.map_name = mapindex_id2name(sd.mapindex);
	segment.in_party = sd.status.party_id != 0;
	segment.started_at_utc = std::time(nullptr);
	segment.first_hit_tick = now;
	segment.last_hit_tick = now;
}

TIMER_FUNC(dps_log_scan) {
	dps_log_close([tick](const s_dps_segment& segment) {
		return DIFF_TICK(tick, segment.last_hit_tick) >= DPS_LOG_COMBAT_IDLE_MS;
	});
	return 0;
}

} // namespace

void dps_log_damage(block_list& src, block_list& target, int64 damage, int64 hp_removed, uint16 skill_id) {
	if (!dps_log_enabled() || damage <= 0 || target.type != BL_MOB)
		return;
	const mob_data& md = reinterpret_cast<const mob_data&>(target);
	// Une invocation de joueur n'est pas un adversaire : la frapper ne mesure rien.
	if (md.special_state.ai != AI_NONE)
		return;
	block_list* master = battle_get_master(&src);
	map_session_data* sd = master != nullptr ? BL_CAST(BL_PC, master) : nullptr;
	if (sd == nullptr)
		return;

	const t_tick now = gettick();
	s_dps_segment& segment = dps_log_open_segments[sd->status.char_id];
	if (segment.char_id == 0) {
		dps_log_open(segment, *sd, now);
	} else if (segment.map_index != sd->mapindex || segment.job_id != sd->status.class_) {
		std::vector<s_dps_segment> closed;
		closed.push_back(std::move(segment));
		dps_log_write(closed);
		dps_log_open(segment, *sd, now);
	}

	segment.last_hit_tick = now;
	segment.damage += damage;
	segment.hp_removed += std::max<int64>(0, hp_removed);
	// Une unité au sol (Storm Gust, Meteor Storm…) frappe pour son lanceur lui-même.
	if (src.type != BL_PC && src.type != BL_SKILL)
		segment.companion_damage += damage;
	++segment.hits;
	if (md.get_bosstype() == BOSSTYPE_MVP)
		segment.hit_mvp = true;
	if (segment.target_block_ids.size() < DPS_LOG_MOST_TRACKED_TARGETS)
		segment.target_block_ids.insert(md.id);
	segment.hp_removed_by_mob_id[static_cast<uint32>(md.mob_id)] += std::max<int64>(0, hp_removed);
	segment.damage_by_skill_id[skill_id] += damage;
}

void do_init_dps_log() {
	add_timer_func_list(dps_log_scan, "dps_log_scan");
	add_timer_interval(gettick() + DPS_LOG_SCAN_EVERY_MS, dps_log_scan, 0, 0, DPS_LOG_SCAN_EVERY_MS);
}

void do_final_dps_log() {
	dps_log_close([](const s_dps_segment&) { return true; });
}
