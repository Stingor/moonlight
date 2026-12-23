// [Stingor] Éprouve src/map/survivors_coop_pace.hpp : le guet sort celui qui retient
// une partie coop, et personne d'autre.
//
// Chaque joueur est simulé tic par tic (20 ms) comme moonclient : il pousse une entrée
// par tic, et s'arrête à 25 tics d'avance sur le moins avancé, 4 tant que la partie n'a
// pas commencé. Il apprend l'avance des autres 300 ms plus tard. Le guet passe chaque
// seconde, et chaque cas se rejoue à dix phases de son passage.
//
// Construction (invite « x64 Native Tools ») :
//   cl /nologo /O2 /EHsc /std:c++17 /utf-8 /W4 /I ..\src\map survivors_coop_pace_test.cpp
// Exécution : survivors_coop_pace_test.exe ; code de sortie 0 si tout passe.

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <deque>
#include <functional>
#include <string>
#include <vector>

#include "survivors_coop_pace.hpp"

namespace {

constexpr int64_t TICK_MS = 20;
constexpr int64_t WATCH_MS = 1000;
constexpr uint32_t DELAY = 4;
constexpr size_t LATENCY_TICKS = 15;
constexpr int64_t SECOND = 1000;
constexpr int64_t GAME_MS = 5 * 60 * SECOND;
constexpr int64_t NEVER = -1;
constexpr int64_t EITHER = -2;
// Un joueur forgé peut ralentir une partie, jamais la figer.
constexpr uint32_t FEWEST_GAME_TICKS = 1000;

struct s_view {
	int64_t now;
	int64_t to_watch;  // d'ici au prochain relevé
	uint32_t through;  // où il en est
	uint32_t honest;   // où en serait un client normal
	uint32_t least;    // le moins avancé des autres
	uint32_t furthest; // le plus avancé des autres
};

struct s_player {
	std::function<uint32_t(const s_view&)> plays;
	int64_t quits_ms = INT64_MAX;
	uint32_t through = 0;
	int64_t heard = 0;
	bool here = true;
	int64_t dropped_ms = -1;
};

s_player when(std::function<bool(int64_t)> active) {
	return s_player{[active](const s_view& view) { return active(view.now) ? view.honest : view.through; }};
}

// Rend le tic où en est la partie à la fin.
uint32_t run(std::vector<s_player>& players, int64_t phase_ms) {
	c_survivors_coop_pace pace;
	std::deque<uint32_t> on_the_wire(LATENCY_TICKS, 0);
	uint32_t least = 0;
	const auto seats_at = [&players](int64_t now) {
		std::vector<s_survivors_coop_seat> seats;
		for (size_t index = 0; index < players.size(); ++index)
			if (players[index].here)
				seats.push_back({static_cast<uint32_t>(index + 1), players[index].through, now - players[index].heard});
		return seats;
	};
	for (int64_t now = TICK_MS; now <= GAME_MS; now += TICK_MS) {
		least = UINT32_MAX;
		for (const s_player& player : players)
			if (player.here)
				least = std::min(least, player.through);
		on_the_wire.push_back(least);
		const uint32_t confirmed = std::max(DELAY, on_the_wire.front() + 1);
		on_the_wire.pop_front();
		const uint32_t lead = confirmed > DELAY ? 25 : 4;
		const int64_t to_watch = (WATCH_MS - (now + phase_ms) % WATCH_MS) % WATCH_MS;
		for (s_player& player : players) {
			if (!player.here)
				continue;
			if (now >= player.quits_ms) {
				player.here = false;
				pace.restart();
				continue;
			}
			s_view view{now, to_watch, player.through, 0, UINT32_MAX, 0};
			for (const s_player& other : players) {
				if (&other == &player || !other.here)
					continue;
				view.least = std::min(view.least, other.through);
				view.furthest = std::max(view.furthest, other.through);
			}
			const uint32_t next = std::max(DELAY, player.through + 1);
			view.honest = next <= confirmed + lead ? next : player.through;
			const uint32_t through = player.plays(view);
			if (through <= player.through)
				continue;
			player.through = through;
			player.heard = now;
			pace.observe(now, seats_at(now));
		}
		if (to_watch != 0)
			continue;
		if (const uint32_t out = pace.watch(now, seats_at(now)); out != 0) {
			players[out - 1].here = false;
			players[out - 1].dropped_ms = now;
			pace.restart();
		}
	}
	return least;
}

int failures = 0;

// `latest` : par joueur, l'instant où il doit être sorti au plus tard, NEVER, ou EITHER si
// le cas n'en juge pas.
void expect(const std::string& name, const std::vector<s_player>& players, const std::vector<int64_t>& latest) {
	int failed = 0;
	for (int64_t phase = 0; phase < WATCH_MS; phase += 5 * TICK_MS) {
		std::vector<s_player> game = players;
		if (run(game, phase) < FEWEST_GAME_TICKS)
			++failed;
		for (size_t index = 0; index < game.size(); ++index) {
			const int64_t dropped = game[index].dropped_ms;
			if (latest[index] == EITHER)
				continue;
			if (latest[index] == NEVER ? dropped >= 0 : dropped < 0 || dropped > latest[index])
				++failed;
		}
	}
	if (failed != 0)
		std::printf("ECHEC %s : %d\n", name.c_str(), failed);
	failures += failed;
}

// Il retient l'équipe `blocks_ms`, bondit devant les autres juste avant un relevé, les
// suit de près `follows_ms`, et recommence. `turn` : son tour, s'ils sont plusieurs.
s_player ambusher(int64_t blocks_ms, int64_t follows_ms, uint32_t ahead_ticks, int64_t turn = 0) {
	int64_t blocked_from = -1;
	int64_t follows_until = 60 * SECOND + turn;
	return s_player{[=](const s_view& view) mutable {
		if (view.now < 60 * SECOND)
			return view.honest;
		if (view.now < follows_until)
			return std::max(view.honest, view.least + ahead_ticks);
		if (blocked_from < 0)
			blocked_from = view.now;
		if (view.now - blocked_from < blocks_ms || view.to_watch > TICK_MS)
			return view.through;
		blocked_from = -1;
		follows_until = view.now + follows_ms;
		return std::max(view.through, view.furthest + ahead_ticks);
	}};
}

} // namespace

int main() {
	const s_player honest = when([](int64_t) { return true; });
	// Dix tics d'avance par tic joué, sans jamais attendre personne.
	const s_player ahead{[](const s_view& view) { return view.through == 0 ? 128u : view.through + 10; }};
	const auto slow = [](int64_t percent) {
		return when([percent](int64_t now) { return now / TICK_MS % 100 * percent / 100 != (now / TICK_MS % 100 + 1) * percent / 100; });
	};
	const auto frozen = [](int64_t from, int64_t to) {
		return when([from, to](int64_t now) { return now < from || now >= to; });
	};
	const auto loads = [](int64_t until) { return when([until](int64_t now) { return now >= until; }); };
	// Un tic neuf toutes les quatorze secondes, passé la première minute.
	const s_player drip = when([](int64_t now) { return now < 60 * SECOND || now % (14 * SECOND) == 0; });
	const s_player burst = when([](int64_t now) { return now < 60 * SECOND || now % (14 * SECOND) < 600; });
	const s_player stuck = frozen(60 * SECOND, INT64_MAX);
	const int64_t slow_deadline = 105 * SECOND;

	expect("quatre joueurs honnetes", {honest, honest, honest, honest}, {NEVER, NEVER, NEVER, NEVER});
	expect("une machine a 30 % de sa vitesse", {honest, slow(30), honest}, {NEVER, NEVER, NEVER});
	expect("un gel de quatorze secondes", {honest, frozen(60 * SECOND, 74 * SECOND)}, {NEVER, NEVER});
	expect("deux gels de quatorze secondes", {honest, when([](int64_t now) { return now % (60 * SECOND) < 46 * SECOND; })},
		{NEVER, NEVER});
	expect("une arene montee en 55 s", {honest, loads(55 * SECOND), honest}, {NEVER, NEVER, NEVER});
	expect("un joueur fige", {honest, stuck, honest}, {NEVER, 77 * SECOND, NEVER});
	expect("deux joueurs figes", {honest, stuck, stuck}, {NEVER, 95 * SECOND, 95 * SECOND});
	expect("un joueur qui n'envoie rien", {honest, loads(INT64_MAX)}, {NEVER, 62 * SECOND});
	expect("le compte-gouttes", {honest, drip, honest}, {NEVER, slow_deadline, NEVER});
	expect("les rafales", {honest, burst}, {NEVER, slow_deadline});
	expect("deux compte-gouttes", {honest, drip, burst, honest}, {NEVER, 2 * slow_deadline, 2 * slow_deadline, NEVER});
	expect("tres en avance, seul avec un honnete", {ahead, honest}, {NEVER, NEVER});
	expect("tres en avance, une arene montee en 55 s", {ahead, loads(55 * SECOND), honest}, {NEVER, NEVER, NEVER});
	expect("tres en avance, un joueur fige", {ahead, stuck, honest}, {NEVER, 77 * SECOND, NEVER});
	expect("tres en avance, un joueur fige apres l'honnete", {ahead, honest, stuck}, {NEVER, NEVER, 77 * SECOND});
	expect("tres en avance, le compte-gouttes", {ahead, drip, honest}, {NEVER, slow_deadline, NEVER});
	s_player leaver = stuck;
	leaver.quits_ms = 75 * SECOND + 300;
	expect("tres en avance, un joueur fige puis parti", {ahead, leaver, honest}, {NEVER, EITHER, NEVER});

	// Le serveur s'arrête une minute alors qu'un joueur est attendu : il n'en répond pas.
	c_survivors_coop_pace paused;
	const std::vector<s_survivors_coop_seat> seats = {{1, 100, 0}, {2, 200, 0}};
	if (paused.watch(SECOND, seats) != 0 || paused.watch(61 * SECOND, seats) != 0) {
		++failures;
		std::printf("ECHEC un arret du serveur : 1\n");
	}

	// L'embuscade : faire sortir un honnête à sa place, le plus lent ou le plus mal en point.
	const std::vector<std::pair<std::string, s_player>> victims = {
		{"un honnete", honest},
		{"une machine a 30 %", slow(30)},
		{"un gel de douze secondes", when([](int64_t now) { return now % (60 * SECOND) < 45 * SECOND || now % (60 * SECOND) >= 57 * SECOND; })},
	};
	for (const auto& [victim, player] : victims) {
		for (const int64_t blocks_ms : {2 * SECOND, 7 * SECOND, 10 * SECOND, 14 * SECOND, 14 * SECOND + 900}) {
			for (const int64_t follows_ms : {int64_t{0}, 3 * SECOND, 10 * SECOND}) {
				for (const uint32_t ahead_ticks : {11u, 40u}) {
					const std::string name = "embuscade contre " + victim + ", " + std::to_string(blocks_ms) + " ms puis " +
						std::to_string(follows_ms) + " ms a " + std::to_string(ahead_ticks) + " tics";
					const s_player one = ambusher(blocks_ms, follows_ms, ahead_ticks);
					const s_player two = ambusher(blocks_ms, follows_ms, ahead_ticks, 5 * SECOND);
					expect(name, {player, one}, {NEVER, EITHER});
					expect(name + ", a deux", {player, one, two}, {NEVER, EITHER, EITHER});
				}
			}
		}
	}

	std::printf(failures == 0 ? "TOUT PASSE\n" : "%d ECHEC(S)\n", failures);
	return failures == 0 ? 0 : 1;
}
