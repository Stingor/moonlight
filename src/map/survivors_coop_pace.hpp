// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

// [Stingor] QUI RETIENT UNE PARTIE COOP, et depuis quand. Une partie avance au pas de
// son joueur le moins avancé : les autres s'arrêtent à leur avance maximale et se
// taisent. Le silence d'un joueur ne dit donc rien ; ce qui compte est le temps où c'est
// LUI que les autres attendent.
//
// LA DETTE D'UN JOUEUR est ce temps, relevé à chaque trame : il est le dernier, loin
// derrière un autre. Chaque tic dont la partie avance efface un peu de toutes les dettes.
// Au plafond, il sort. Ainsi :
//   - un joueur figé sort au bout du plafond ;
//   - un joueur au compte-gouttes ou par rafales aussi, puisque la partie n'avance guère ;
//   - un joueur honnête qu'un autre bloquait ne doit rien : le temps qu'il lui faut pour
//     repartir est le seul qu'on lui compte, quoi que fassent les autres.
//
// Qui n'a encore rien envoyé monte son arène : il a son propre délai, et les autres ne
// doivent rien en l'attendant.
//
// Sans dépendance au serveur : tools/survivors_coop_pace_test.cpp l'éprouve seul.

#ifndef SURVIVORS_COOP_PACE_HPP
#define SURVIVORS_COOP_PACE_HPP

#include <algorithm>
#include <cstdint>
#include <unordered_map>
#include <vector>

constexpr int64_t SURVIVORS_COOP_MOST_OWED_MS = 15 * 1000;
constexpr int64_t SURVIVORS_COOP_FIRST_FRAME_MS = 60 * 1000;
constexpr uint32_t SURVIVORS_COOP_BEHIND_TICKS = 10;
// Ce qu'un tic de partie efface d'une dette. Un tic dure 20 ms : une partie que le même
// joueur retient sans cesse doit tenir 15 % de sa vitesse. Des complices qui se relaient
// se partagent la dette : 8 % à deux, 5 % à trois.
constexpr int64_t SURVIVORS_COOP_FORGIVEN_PER_TICK_MS = 133;
// Le guet passe chaque seconde. Un temps plus long que ceci entre deux relevés est un arrêt
// du serveur, dont personne ne répond.
constexpr int64_t SURVIVORS_COOP_MOST_BETWEEN_MS = 2 * 1000;

struct s_survivors_coop_seat {
	uint32_t char_id = 0;
	uint32_t through_tick = 0; // 0 : rien encore envoyé
	int64_t silent_ms = 0;     // depuis sa dernière trame, ou le départ
};

class c_survivors_coop_pace {
public:
	// Un joueur vient de sortir : la partie repart sans dette.
	void restart() {
		this->owed_ms.clear();
		this->awaited.clear();
		this->least_tick = 0;
	}

	// À chaque trame reçue, une fois son tic noté, et à chaque relevé.
	void observe(int64_t now_ms, const std::vector<s_survivors_coop_seat>& seats) {
		if (seats.empty())
			return;
		for (const uint32_t char_id : this->awaited)
			this->owed_ms[char_id] += std::min(now_ms - this->observed_ms, SURVIVORS_COOP_MOST_BETWEEN_MS);
		this->observed_ms = now_ms;
		this->awaited.clear();

		uint32_t least = seats.front().through_tick;
		uint32_t furthest = least;
		for (const s_survivors_coop_seat& seat : seats) {
			least = std::min(least, seat.through_tick);
			furthest = std::max(furthest, seat.through_tick);
		}
		const int64_t forgiven = (static_cast<int64_t>(least) - this->least_tick) * SURVIVORS_COOP_FORGIVEN_PER_TICK_MS;
		for (auto& [char_id, owed] : this->owed_ms)
			owed = std::max<int64_t>(owed - forgiven, 0);
		this->least_tick = least;
		if (least == 0 || furthest - least <= SURVIVORS_COOP_BEHIND_TICKS)
			return;
		for (const s_survivors_coop_seat& seat : seats) {
			if (seat.through_tick == least)
				this->awaited.push_back(seat.char_id);
		}
	}

	// Le char_id à sortir de la partie, ou 0. Un seul par relevé : les autres se jugent
	// une fois celui-ci parti.
	uint32_t watch(int64_t now_ms, const std::vector<s_survivors_coop_seat>& seats) {
		this->observe(now_ms, seats);
		const bool started = std::any_of(seats.begin(), seats.end(),
			[](const s_survivors_coop_seat& seat) { return seat.through_tick != 0; });
		uint32_t culprit = 0;
		int64_t most_owed = SURVIVORS_COOP_MOST_OWED_MS;
		for (const s_survivors_coop_seat& seat : seats) {
			if (seat.through_tick == 0 && started && seat.silent_ms >= SURVIVORS_COOP_FIRST_FRAME_MS)
				return seat.char_id;
			const auto owed = this->owed_ms.find(seat.char_id);
			if (owed != this->owed_ms.end() && owed->second >= most_owed) {
				most_owed = owed->second;
				culprit = seat.char_id;
			}
		}
		return culprit;
	}

private:
	std::unordered_map<uint32_t, int64_t> owed_ms;
	// Ceux que les autres attendent depuis `observed_ms`, et le tic où en est la partie.
	std::vector<uint32_t> awaited;
	int64_t observed_ms = 0;
	int64_t least_tick = 0;
};

#endif /* SURVIVORS_COOP_PACE_HPP */
