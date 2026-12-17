// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

// [Stingor] La mémoire du sol enneigé : voir l'en-tête.

#include "ground_memory.hpp"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <unordered_map>
#include <vector>

#include <common/socket.hpp>
#include <common/timer.hpp>
#include <common/utils.hpp>

#include "clif.hpp"
#include "map.hpp"
#include "npc.hpp"
#include "packets.hpp"
#include "pc.hpp"
#include "skill.hpp"
#include "status.hpp"

namespace {

// Au-delà, un pas est effacé chez tout le monde, puis la trace d'un sort. Les durées du
// client (ground_marks.cpp) : kPress pour un pas, kMelt, la plus longue, pour un sort.
constexpr t_tick kStepLifeMs = 45000;
constexpr t_tick kSkillLifeMs = 70000;
// Ce que dure au sol la neige d'un sort, sur une carte où il ne neige pas.
constexpr t_tick kColdLifeMs = 60000;
constexpr size_t kMostColdSkills = 64;
// Un coup frappé n'efface pas un sort visé plus récent que cela.
constexpr t_tick kAimedHoldsMs = 60000;
// De combien de cases le joueur s'éloigne avant d'apprendre ce qui entre en vue.
constexpr int32 kCellsBetweenSends = 8;
constexpr size_t kMostEntriesPerPacket = 800;
// Ce qu'un envoi porte au plus, les traces les plus jeunes d'abord.
constexpr size_t kMostEntriesPerSend = 3000;
constexpr t_tick kTicksPerAge = 100;

struct s_ground_skill {
	t_tick tick = 0; // 0 : rien
	uint16 skill_id = 0;
	bool aimed = false;
};

struct s_ground_cell {
	t_tick step_tick = 0; // 0 : aucun pas
	uint16 walker_class = 0;
	uint8 dir = 0;
	s_ground_skill skill;
};

struct s_cold_skill {
	int16 x = 0;
	int16 y = 0;
	s_ground_skill skill;
};

struct s_ground_memory {
	// Le début, en ticks ; 0 : il ne neige pas, ou le début n'a pas été vu.
	t_tick snow_since = 0;
	t_tick rain_since = 0;
	// La grille, vide tant que rien n'a marqué la neige ; ses dimensions.
	std::vector<s_ground_cell> cells;
	int16 xs = 0;
	int16 ys = 0;
	// Les sorts de froid d'une carte sans neige, du plus vieux au plus jeune.
	std::vector<s_cold_skill> cold;
};

std::unordered_map<int16, s_ground_memory> memories;

// Un carré de vue, bornes comprises.
struct s_square {
	int32 x0;
	int32 y0;
	int32 x1;
	int32 y1;
	bool holds(int32 x, int32 y) const { return x >= x0 && x <= x1 && y >= y0 && y <= y1; }
};

// Vrai sur une carte dont le client peint la neige : le drapeau, ou Lutie, où il
// neige toujours.
bool snowy(const map_data& mapdata) {
	static const int16 lutie = map_mapname2mapid("xmas");
	static const int16 lutie_field = map_mapname2mapid("xmas_fild01");
	return mapdata.getMapFlag(MF_SNOW) != 0 || (mapdata.m >= 0 && (mapdata.m == lutie || mapdata.m == lutie_field));
}

// LES SORTS QUI POSENT LEUR PROPRE NEIGE, et que le client peint sans météo. La table
// du client (skill_ground_marks.cpp) donne à ceux-là la sorte « neige posée ».
bool snows_by_itself(uint16 skill_id) {
	switch (skill_id) {
		case WZ_STORMGUST:
		case WL_FROSTMISTY:
		case SO_DIAMONDDUST:
		case AG_RAIN_OF_CRYSTAL:
		case EM_DIAMOND_STORM:
		case HN_JACK_FROST_NOVA:
			return true;
		default:
			return false;
	}
}

// Rend la grille au système : une affectation vide garderait sa capacité.
void release_cells(s_ground_memory& memory) {
	std::vector<s_ground_cell>().swap(memory.cells);
}

// CE QUE LE DRAPEAU DIT L'EMPORTE : un rechargement des scripts l'éteint sans passer
// par ground_memory_mapflag.
void reconcile(const map_data& mapdata, s_ground_memory& memory) {
	if (mapdata.getMapFlag(MF_SNOW) == 0)
		memory.snow_since = 0;
	if (mapdata.getMapFlag(MF_RAIN) == 0)
		memory.rain_since = 0;
	if (!snowy(mapdata))
		release_cells(memory);
}

// La case de la grille, allouée au premier besoin ; nullptr hors de la carte.
s_ground_cell* cell_at(const map_data& mapdata, int32 x, int32 y) {
	if (x < 0 || y < 0 || x >= mapdata.xs || y >= mapdata.ys)
		return nullptr;
	s_ground_memory& memory = memories[mapdata.m];
	if (memory.cells.empty() || memory.xs != mapdata.xs || memory.ys != mapdata.ys) {
		memory.xs = mapdata.xs;
		memory.ys = mapdata.ys;
		memory.cells.assign(static_cast<size_t>(mapdata.xs) * static_cast<size_t>(mapdata.ys), s_ground_cell{});
	}
	return &memory.cells[static_cast<size_t>(y) * static_cast<size_t>(memory.xs) + static_cast<size_t>(x)];
}

bool alive(t_tick tick, t_tick now, t_tick life) {
	return tick != 0 && DIFF_TICK(now, tick) >= 0 && DIFF_TICK(now, tick) < life;
}

PACKET_ZC_MOONLIGHT_GROUND_MARKS_sub entry_at(int32 x, int32 y, t_tick tick, t_tick now) {
	PACKET_ZC_MOONLIGHT_GROUND_MARKS_sub entry = {};
	entry.x = static_cast<int16>(x);
	entry.y = static_cast<int16>(y);
	entry.ageDs = static_cast<uint16>(DIFF_TICK(now, tick) / kTicksPerAge);
	return entry;
}

void add_skill(std::vector<PACKET_ZC_MOONLIGHT_GROUND_MARKS_sub>& entries, int32 x, int32 y, const s_ground_skill& skill, t_tick now) {
	PACKET_ZC_MOONLIGHT_GROUND_MARKS_sub entry = entry_at(x, y, skill.tick, now);
	entry.kind = skill.aimed ? MOONLIGHT_GROUND_MARK_AIMED : MOONLIGHT_GROUND_MARK_STRUCK;
	entry.what = skill.skill_id;
	entries.push_back(entry);
}

// CE QUE COUVRE `view` et que `known` ne couvrait pas. `known` nul : tout.
std::vector<PACKET_ZC_MOONLIGHT_GROUND_MARKS_sub> marks_in(const s_ground_memory& memory, const s_square& view, const s_square* known, t_tick now) {
	std::vector<PACKET_ZC_MOONLIGHT_GROUND_MARKS_sub> entries;
	if (!memory.cells.empty()) {
		for (int32 y = std::max(view.y0, 0); y <= std::min<int32>(view.y1, memory.ys - 1); ++y) {
			for (int32 x = std::max(view.x0, 0); x <= std::min<int32>(view.x1, memory.xs - 1); ++x) {
				if (known != nullptr && known->holds(x, y))
					continue;
				const s_ground_cell& cell = memory.cells[static_cast<size_t>(y) * static_cast<size_t>(memory.xs) + static_cast<size_t>(x)];
				if (alive(cell.step_tick, now, kStepLifeMs)) {
					PACKET_ZC_MOONLIGHT_GROUND_MARKS_sub entry = entry_at(x, y, cell.step_tick, now);
					entry.kind = MOONLIGHT_GROUND_MARK_STEP;
					entry.dir = cell.dir;
					entry.what = cell.walker_class;
					entries.push_back(entry);
				}
				if (alive(cell.skill.tick, now, kSkillLifeMs))
					add_skill(entries, x, y, cell.skill, now);
			}
		}
	}
	for (const s_cold_skill& cold : memory.cold) {
		if (alive(cold.skill.tick, now, kColdLifeMs) && view.holds(cold.x, cold.y) && (known == nullptr || !known->holds(cold.x, cold.y)))
			add_skill(entries, cold.x, cold.y, cold.skill, now);
	}
	return entries;
}

void send_marks(map_session_data& sd, std::vector<PACKET_ZC_MOONLIGHT_GROUND_MARKS_sub> entries) {
	if (entries.size() > kMostEntriesPerSend) {
		std::nth_element(entries.begin(), entries.begin() + kMostEntriesPerSend, entries.end(),
			[](const auto& left, const auto& right) { return left.ageDs < right.ageDs; });
		entries.resize(kMostEntriesPerSend);
	}
	for (size_t from = 0; from < entries.size(); from += kMostEntriesPerPacket) {
		const size_t count = std::min(entries.size() - from, kMostEntriesPerPacket);
		const size_t body = count * sizeof(PACKET_ZC_MOONLIGHT_GROUND_MARKS_sub);
		std::vector<uint8> packet(sizeof(PACKET_ZC_MOONLIGHT_GROUND_MARKS) + body);
		PACKET_ZC_MOONLIGHT_GROUND_MARKS* p = reinterpret_cast<PACKET_ZC_MOONLIGHT_GROUND_MARKS*>(packet.data());
		p->packetType = HEADER_ZC_MOONLIGHT_GROUND_MARKS;
		p->packetLength = static_cast<int16>(packet.size());
		std::memcpy(packet.data() + sizeof(PACKET_ZC_MOONLIGHT_GROUND_MARKS), entries.data() + from, body);
		clif_send(packet.data(), static_cast<int32>(packet.size()), &sd, SELF);
	}
}

// L'âge d'un temps allumé, au moins un ; 0 s'il ne tombe rien. Un drapeau allumé
// sans qu'on l'ait vu — copié d'une autre carte — commence à cette lecture.
uint32 weather_age(const map_data& mapdata, int16 mapflag, t_tick s_ground_memory::*since, t_tick now) {
	if (mapdata.getMapFlag(mapflag) == 0)
		return 0;
	t_tick& start = memories[mapdata.m].*since;
	if (start == 0)
		start = now;
	return static_cast<uint32>(cap_value(DIFF_TICK(now, start), 1, std::numeric_limits<int32>::max()));
}

s_square around(int32 x, int32 y, int32 range) {
	return { x - range, y - range, x + range, y + range };
}

// Un PNJ que rien ne montre marche sans laisser de trace, comme une unité cachée.
bool unseen(const block_list& bl) {
	return clif_unit_concealed(bl) || (bl.type == BL_NPC && reinterpret_cast<const npc_data&>(bl).is_invisible);
}

bool listens(const map_session_data& sd) {
	return sd.state.client_verified && sd.prev != nullptr && session_isActive(sd.fd);
}

// Dit à cette session le temps de la carte `m`, et les traces autour de la case donnée.
void tell_ground(map_session_data& sd, int16 m, int32 x, int32 y) {
	const map_data* mapdata = map_getmapdata(m);
	if (mapdata == nullptr)
		return;
	const t_tick now = gettick();
	const auto memory = memories.find(m);
	if (memory != memories.end())
		reconcile(*mapdata, memory->second);

	PACKET_ZC_MOONLIGHT_WEATHER weather = {};
	weather.packetType = HEADER_ZC_MOONLIGHT_WEATHER;
	weather.packetLength = static_cast<int16>(sizeof(weather));
	weather.snowMs = weather_age(*mapdata, MF_SNOW, &s_ground_memory::snow_since, now);
	weather.rainMs = weather_age(*mapdata, MF_RAIN, &s_ground_memory::rain_since, now);
	if (weather.snowMs != 0 || weather.rainMs != 0)
		clif_send(&weather, sizeof(weather), &sd, SELF);

	// ⚠ RELUE : `weather_age` a pu créer la mémoire de cette carte.
	const auto marked = memories.find(m);
	if (marked != memories.end() && !map_flag_vs(m))
		send_marks(sd, marks_in(marked->second, around(x, y, pc_view_range(sd)), nullptr, now));
}

} // namespace

void ground_memory_mapflag(int16 m, int16 mapflag, bool was_on, bool on) {
	if ((mapflag != MF_SNOW && mapflag != MF_RAIN) || was_on == on)
		return;
	s_ground_memory& memory = memories[m];
	const t_tick since = on ? gettick() : 0;
	if (mapflag == MF_RAIN) {
		memory.rain_since = since;
		return;
	}
	// UNE NEIGE NEUVE N'A PAS DE TRACES, et celle qui cesse rend sa mémoire.
	memory.snow_since = since;
	release_cells(memory);
}

void ground_memory_forget_map(int16 m) {
	memories.erase(m);
}

void ground_memory_step(const block_list& bl, enum directions dir) {
	const map_data* mapdata = map_getmapdata(bl.m);
	if (mapdata == nullptr || dir <= DIR_CENTER || dir >= DIR_MAX || !snowy(*mapdata) || map_flag_vs(bl.m) || unseen(bl))
		return;
	s_ground_cell* cell = cell_at(*mapdata, bl.x, bl.y);
	if (cell == nullptr)
		return;
	const view_data* view = status_get_viewdata(&bl);
	cell->step_tick = gettick();
	cell->walker_class = view != nullptr ? static_cast<uint16>(cap_value(view->look[LOOK_BASE], 0, UINT16_MAX)) : 0;
	cell->dir = static_cast<uint8>(dir);
}

void ground_memory_skill(int16 m, int32 x, int32 y, uint16 skill_id, bool aimed) {
	const map_data* mapdata = map_getmapdata(m);
	if (mapdata == nullptr || skill_id == 0)
		return;
	// ⚠ CE TEST D'ABORD : chaque coup du serveur passe ici, et presque aucun sur la neige.
	const bool on_snow = snowy(*mapdata);
	if (!on_snow && !(aimed && snows_by_itself(skill_id)))
		return;
	if (map_flag_vs(m) || skill_get_inf2(skill_id, INF2_ISTRAP))
		return;
	const t_tick now = gettick();
	const s_ground_skill skill{ now, skill_id, aimed };
	if (on_snow) {
		s_ground_cell* cell = cell_at(*mapdata, x, y);
		if (cell != nullptr && (aimed || !cell->skill.aimed || !alive(cell->skill.tick, now, kAimedHoldsMs)))
			cell->skill = skill;
		return;
	}
	if (x < 0 || y < 0 || x >= mapdata->xs || y >= mapdata->ys)
		return;
	std::vector<s_cold_skill>& cold = memories[m].cold;
	cold.erase(std::remove_if(cold.begin(), cold.end(), [now](const s_cold_skill& kept) { return !alive(kept.skill.tick, now, kColdLifeMs); }), cold.end());
	if (cold.size() >= kMostColdSkills)
		cold.erase(cold.begin());
	cold.push_back({ static_cast<int16>(x), static_cast<int16>(y), skill });
}

void ground_memory_announce(map_session_data& sd, int16 m, int32 x, int32 y) {
	if (sd.state.client_verified && session_isActive(sd.fd))
		tell_ground(sd, m, x, y);
}

void ground_memory_arrival(map_session_data& sd) {
	if (!listens(sd))
		return;
	sd.moon_ground_told_x = sd.x;
	sd.moon_ground_told_y = sd.y;
	sd.moon_ground_told_range = static_cast<int16>(pc_view_range(sd));
	tell_ground(sd, sd.m, sd.x, sd.y);
}

void ground_memory_walk(map_session_data& sd) {
	if (!listens(sd))
		return;
	const int32 told_x = sd.moon_ground_told_x;
	const int32 told_y = sd.moon_ground_told_y;
	const int32 told_range = sd.moon_ground_told_range;
	if (std::max(std::abs(sd.x - told_x), std::abs(sd.y - told_y)) < kCellsBetweenSends)
		return;
	sd.moon_ground_told_x = sd.x;
	sd.moon_ground_told_y = sd.y;
	const int32 range = pc_view_range(sd);
	sd.moon_ground_told_range = static_cast<int16>(range);
	const map_data* mapdata = map_getmapdata(sd.m);
	const auto memory = memories.find(sd.m);
	if (mapdata == nullptr || memory == memories.end() || map_flag_vs(sd.m))
		return;
	reconcile(*mapdata, memory->second);
	// CE QU'IL A VU SANS CESSE depuis le dernier envoi : ce carré-là, moins ce dont
	// il s'est écarté entre les deux.
	const s_square known = around(told_x, told_y, told_range - kCellsBetweenSends);
	send_marks(sd, marks_in(memory->second, around(sd.x, sd.y, range), &known, gettick()));
}
