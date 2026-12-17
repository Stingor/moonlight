// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

// [Stingor] LA MÉMOIRE DU SOL ENNEIGÉ, que moonclient peint : depuis quand il neige
// ou pleut sur une carte, et les pas et les sorts qui ont marqué la neige dans les
// dernières secondes. Le client voit lui-même ce qui se passe devant lui ; ceci dit
// le reste à qui arrive ou s'approche (ZC 0x0F8A et 0x0F8B).
//
// Rien n'est enregistré en base, et rien ici n'entre dans une règle de jeu.
//
// 🔴 ELLE NE DOIT RIEN APPRENDRE DE QUI SE CACHE : une unité dérobée au regard ne
// laisse rien, un piège non plus, et une carte d'affrontement ne dit aucune trace.

#ifndef MAP_GROUND_MEMORY_HPP
#define MAP_GROUND_MEMORY_HPP

#include <common/cbasetypes.hpp>

#include "path.hpp"

struct block_list;
class map_session_data;

// Un drapeau de carte passe de `was_on` à `on`. Ne regarde que MF_SNOW et MF_RAIN.
void ground_memory_mapflag(int16 m, int16 mapflag, bool was_on, bool on);

// La carte disparaît : son indice resservira.
void ground_memory_forget_map(int16 m);

// `bl` vient de poser le pied sur sa case, dans la direction `dir`.
void ground_memory_step(const block_list& bl, enum directions dir);

// Une compétence vise une case, ou frappe ce qui s'y tient.
void ground_memory_skill(int16 m, int32 x, int32 y, uint16 skill_id, bool aimed);

// Ce joueur part pour cette case d'une autre carte : il en apprend le temps et les traces
// AVANT de la charger, pour qu'elle s'ouvre déjà blanche. ⚠ APRÈS l'ordre de changer de
// carte, qui effacerait ce qu'on aurait dit avant lui.
void ground_memory_announce(map_session_data& sd, int16 m, int32 x, int32 y);

// Tout ce que ce joueur a sous les yeux : à l'arrivée sur une carte, à la
// vérification de sa session, et à un @refresh.
void ground_memory_arrival(map_session_data& sd);

// Ce joueur a fait un pas : il apprend ce qui entre dans sa vue.
void ground_memory_walk(map_session_data& sd);

#endif /* MAP_GROUND_MEMORY_HPP */
