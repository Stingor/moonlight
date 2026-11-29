// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

// [Stingor] LES ÉVÉNEMENTS EN COURS, que moonclient montre en pastilles sous sa
// minimap (ZC_MOONLIGHT_EVENTS, 0x0F71).
//
// Le serveur tient un état par genre d'événement et en envoie l'ENTIER : à
// l'arrivée d'un joueur sur une carte, et à tous à chaque changement. Ce qui
// est en cours se dit ici ; le chat garde les annonces de début, qui
// s'adressent à tout le serveur à un instant donné.
//
// Deux sources, et l'une rattrape l'autre :
//   - les drapeaux du serveur allument et éteignent d'office leur genre :
//     starteventexp / stopeventexp, starteventdrop / stopeventdrop, et le début
//     et la fin d'une guerre de guilde. Un état ne peut donc pas survivre à
//     l'événement qu'il décrit ;
//   - les scripts précisent par moonlighteventon / moonlighteventoff : la durée,
//     l'ampleur, le château en jeu, et les événements que seul un script connaît
//     (invasion, Happy Hour du champ de bataille).

#ifndef MAP_MOONLIGHT_EVENTS_HPP
#define MAP_MOONLIGHT_EVENTS_HPP

#include <common/cbasetypes.hpp>

class map_session_data;

// 🔴 GRAVÉS : le client lit ces numéros sur le fil, et les scripts les
// nomment par leur constante (MOONLIGHT_EVENT_*). Un genre s'ajoute à la fin.
enum e_moonlight_event : uint8 {
	MOONLIGHT_EVENT_WOE = 1,
	MOONLIGHT_EVENT_EXP = 2,
	MOONLIGHT_EVENT_DROP = 3,
	MOONLIGHT_EVENT_INVASION = 4,
	MOONLIGHT_EVENT_BG_HAPPY_HOUR = 5,
	MOONLIGHT_EVENT_MAX
};

// Vrai pour un numéro de genre connu.
bool moonlight_event_valid(int64 kind);

// UN ÉVÉNEMENT EST EN COURS, ou se précise. `seconds_left` 0 : fin inconnue.
// `value` : son ampleur en pourcent (x2 = 200), 0 si elle ne se dit pas.
// `detail` : le château en jeu, la carte envahie... ou nullptr. Toutes les
// sessions vérifiées l'apprennent, sauf si rien n'a changé.
void moonlight_event_on(e_moonlight_event kind, uint32 seconds_left, uint16 value, const char* detail);

// LE DÉBUT VU PAR UN DRAPEAU DU SERVEUR : allume le genre sans rien en dire de
// plus, et ne touche pas à ce qu'un script en a déjà dit.
void moonlight_event_flagged_on(e_moonlight_event kind, uint16 value);

// L'événement est fini. Rien ne part s'il ne courait pas.
void moonlight_event_off(e_moonlight_event kind);

// L'état entier, à cette session seule — à l'arrivée sur une carte.
void moonlight_events_send(map_session_data& sd);

#endif /* MAP_MOONLIGHT_EVENTS_HPP */
