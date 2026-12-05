// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#ifndef ARMORY_HPP
#define ARMORY_HPP

#include <vector>

#include <common/cbasetypes.hpp>
#include <common/mmo.hpp> // struct item

class map_session_data;

/**
 * Armurerie [Stingor] : un conteneur réservé à l'équipement et aux costumes,
 * commun à tous les personnages de tous les comptes de jeu d'un même COMPTE
 * MOONLIGHT (login.user_id).
 *
 * Comme l'album de cartes, elle vit hors du système de storage : une table que
 * le map-server écrit lui-même, sans passer par le char-server. Le schéma et ses
 * raisons sont dans sql-files/armory.sql.
 *
 * ── LA LIGNE SQL EST LA VÉRITÉ ──────────────────────────────────────────────
 *
 * Ce module ne garde AUCUNE copie des pièces en mémoire. Un même compte
 * Moonlight peut avoir plusieurs comptes de jeu en ligne, et une copie par
 * session finit par mentir. Chaque geste suit donc quatre règles :
 *   1. l'écriture est UNE requête relative et conditionnelle
 *      (« ... WHERE state = rangée », « INSERT IGNORE » sous clé unique) ;
 *   2. le nombre de LIGNES TOUCHÉES dit si le geste a eu lieu ;
 *   3. le sac ne bouge qu'APRÈS le oui de la base ;
 *   4. le sac est sauvegardé aussitôt.
 *
 * ── CE QU'UN APPELANT DÉSIGNE ───────────────────────────────────────────────
 *
 * Un dépôt désigne une PLACE DU SAC de la session ou le NUMÉRO LOCAL
 * (`piece_no`) d'une pièce sortie, un retrait un NUMÉRO LOCAL du compte
 * Moonlight de la session. Aucune fonction d'ici ne
 * reçoit un `unique_id`, un compte ou un personnage : ils se lisent dans la
 * session, et la pièce se relit en base au moment d'écrire. Un paquet bâti sur
 * ces fonctions ne peut donc viser que ce que son émetteur porte.
 */

/// L'état d'une ligne de `armory_piece`. Écrit tel quel en base.
enum e_armory_piece_state : uint8 {
	ARMORY_PIECE_STORED = 0, ///< rangée : la ligne EST la pièce
	ARMORY_PIECE_OUT = 1,    ///< sortie : la pièce est dans un sac, la ligne garde sa place
};

/// Le verdict d'un geste. Les valeurs sont STABLES : elles iront sur le fil.
enum e_armory_result : uint8 {
	ARMORY_OK = 0,
	ARMORY_FAIL,           ///< refus sans nom : place vide, base en échec
	ARMORY_NO_ACCOUNT,     ///< ce compte de jeu n'est lié à aucun compte Moonlight
	ARMORY_IN_USE,         ///< un autre compte de jeu du compte Moonlight la tient
	ARMORY_NOT_OPEN,       ///< la session ne tient pas l'armurerie
	ARMORY_BUSY,           ///< échange, boutique, PNJ, storage ouvert
	ARMORY_NO_PERMISSION,  ///< le groupe du compte ne peut pas donner d'objets
	ARMORY_NOT_EQUIPMENT,  ///< ni arme ni armure (un costume est une armure)
	ARMORY_RENTAL,         ///< location
	ARMORY_BOUND,          ///< liée à une guilde, à un groupe ou à un personnage
	ARMORY_EQUIP_SWITCH,   ///< inscrite à l'échange rapide d'équipement
	ARMORY_NOT_STORABLE,   ///< ce que le storage refuse aussi (fiche de l'objet)
	ARMORY_FULL,           ///< le plafond de pièces est atteint
	ARMORY_DUPLICATE,      ///< cet exemplaire est déjà rangé : une duplication
	ARMORY_NO_PIECE,       ///< aucun numéro pareil dans cette armurerie
	ARMORY_PIECE_AWAY,     ///< la pièce est sortie : elle n'est pas là
	ARMORY_INVENTORY_FULL, ///< aucune case libre dans le sac
	ARMORY_OVERWEIGHT,     ///< le sac ne porte pas ce poids
	ARMORY_ITEM_GONE,      ///< l'objet n'existe plus dans la base d'objets
	ARMORY_UNAVAILABLE,    ///< le char-server est absent : le sac ne serait pas sauvegardé
	ARMORY_TOO_FAST,       ///< la commande dépasse la cadence de sa famille
	ARMORY_NOT_IN_BAG,     ///< la pièce sortie n'est pas dans le sac de la session
	ARMORY_ALREADY_STORED, ///< la pièce désignée par son numéro est déjà rangée
	ARMORY_EQUIP_LOCKED,   ///< le personnage ne peut pas changer d'équipement maintenant : mort, statut, blocage
	ARMORY_NO_SET,         ///< aucun set de ce numéro dans cette armurerie
	ARMORY_SETS_FULL,      ///< le plafond de sets est atteint
	ARMORY_BAD_NAME,       ///< nom de set vide, mal formé ou porteur d'un caractère de contrôle
	ARMORY_BAD_PLACE,      ///< la place n'existe pas, ou la pièce ne s'y porte pas
};

/// Une ligne de `armory_piece`.
struct s_armory_piece {
	uint32 piece_no;
	e_armory_piece_state state;
	/// L'objet. `amount` vaut 1 ; `equip`, `equipSwitch` et `expire_time` valent 0.
	struct item item;
	uint32 stored_by_account;
	uint32 stored_by_char;
	uint32 holder_account; ///< 0 tant qu'elle est rangée
	uint32 holder_char;
	/// Le nom du personnage `holder_char`. Seule armory_list() le lit ; vide
	/// quand la pièce est rangée ou que le personnage n'existe plus.
	char holder_name[NAME_LENGTH];
};

/**
 * ── LE VERROU ───────────────────────────────────────────────────────────────
 *
 * Un seul compte de jeu du compte Moonlight tient l'armurerie à la fois.
 * armory_open() le prend ou répond ARMORY_IN_USE, chaque geste l'exige,
 * armory_close() le rend, et map_quit() aussi : une déconnexion, même brutale,
 * ne le laisse pas pris. Un porteur qui n'est plus en ligne est remplacé. Un
 * vendeur en autotrade n'est pas un porteur : il n'a plus de client pour la
 * fermer, et l'armurerie se ferme à son passage en autotrade.
 *
 * Aucun geste n'écrit quand le char-server est absent (ARMORY_UNAVAILABLE) :
 * la table serait écrite et le sac ne serait pas sauvegardé.
 *
 * Elle s'ouvre partout où le storage s'ouvre, sous les mêmes gardes que
 * l'album : ni échange, ni boutique de joueur ou de PNJ, ni troc, ni PNJ, ni
 * storage ouvert, ni interface qui tient une case du sac (raffinage,
 * enchantement, réforme).
 */
e_armory_result armory_open( map_session_data* sd );
void armory_close( map_session_data* sd );
bool armory_is_open( const map_session_data* sd );

/**
 * Range la pièce de la place `inv_index` du sac de la session.
 *
 * Une pièce portée est retirée du personnage, sous les refus qu'il
 * rencontrerait en la retirant à la main (ARMORY_EQUIP_LOCKED). Une pièce sans
 * `unique_id` en reçoit un. Une pièce déjà connue de cette armurerie à l'état « sortie »
 * retrouve sa ligne et son numéro ; sinon elle reçoit un numéro neuf.
 *
 * @param piece reçoit la ligne telle qu'elle est en base après le geste
 */
e_armory_result armory_deposit( map_session_data* sd, int16 inv_index, s_armory_piece* piece = nullptr, bool save = true );

/**
 * Rend au sac de la session la pièce de numéro `piece_no`.
 *
 * Le sort de la ligne se tire des SETS, et de rien d'autre : une pièce qu'un
 * set cite garde sa ligne, marquée « sortie » ; une pièce hors set la perd.
 * Aucun appelant, aucun paquet ne porte ce choix.
 *
 * @param piece reçoit la ligne telle qu'elle était rangée, marquée sortie
 * @param row_kept reçoit vrai si la ligne est restée
 */
e_armory_result armory_withdraw( map_session_data* sd, uint32 piece_no, s_armory_piece* piece = nullptr, bool save = true, bool* row_kept = nullptr );

/**
 * Range la pièce SORTIE de numéro `piece_no`, que la session a dans son sac.
 *
 * Le numéro désigne la ligne ; le serveur retrouve lui-même la pièce dans le
 * sac de la session, par l'`unique_id` de la ligne. ARMORY_NOT_IN_BAG si elle
 * n'y est pas, ARMORY_ALREADY_STORED si la ligne est rangée.
 */
e_armory_result armory_deposit_piece( map_session_data* sd, uint32 piece_no, s_armory_piece* piece = nullptr, bool save = true );

/**
 * Range l'équipement du sac que le personnage ne porte pas et que l'armurerie
 * accepte, `max_pieces` pièces au plus, puis sauvegarde le sac une fois.
 *
 * Une pièce refusée pour elle-même (un doublon) reste au sac et le balayage
 * continue ; le plafond ou une panne l'arrêtent.
 *
 * @param stored reçoit les lignes des pièces rangées
 * @param remaining reçoit le nombre de pièces acceptables restées au sac
 * @return ARMORY_OK, ou ce qui a arrêté le balayage
 */
e_armory_result armory_deposit_unworn( map_session_data* sd, uint16 max_pieces, std::vector<s_armory_piece>& stored, uint16& remaining );

/// La place du sac de la session qui porte cet exemplaire, ou -1.
int16 armory_find_in_bag( const map_session_data* sd, uint64 unique_id );

/// Lit toutes les lignes du compte Moonlight de la session, par numéro
/// croissant, avec le nom de qui tient chaque pièce sortie. Ne demande pas le
/// verrou : elle n'écrit rien. Une ligne illisible fait échouer la lecture
/// entière : une liste partielle passerait pour l'armurerie.
e_armory_result armory_list( map_session_data* sd, std::vector<s_armory_piece>& pieces );

/// La pièce de cette place du sac entrerait-elle ? Les mêmes refus que
/// armory_deposit(), sans rien écrire et sans exiger le verrou.
e_armory_result armory_check_item( map_session_data* sd, int16 inv_index );

/// Envoie le sac au char-server pour qu'il le range en base. Un appelant qui
/// enchaîne plusieurs gestes passe `save = false` et l'appelle une fois.
void armory_save_inventory( map_session_data* sd );

/// Le nom d'un verdict, pour les messages du staff et le journal.
const char* armory_result_name( e_armory_result result );

/**
 * ── LES SETS ────────────────────────────────────────────────────────────────
 *
 * Un set est un nom et des places ; chaque place cite une pièce par son numéro
 * local. Une pièce peut servir plusieurs sets, et un set ne possède rien :
 * le supprimer ne supprime aucune pièce.
 *
 * Un set a deux étages de dix places, numérotées par le rang du bit
 * d'emplacement du serveur : `slot = étage * 10 + place`.
 *
 *   place   0 coiffe basse · 1 arme · 2 cape · 3 accessoire · 4 armure
 *           5 bouclier · 6 chaussures · 7 accessoire · 8 coiffe haute
 *           9 coiffe du milieu
 *   étage   0 Général : les dix places.
 *           1 Costume : les places 0, 2, 8 et 9 seulement.
 *
 * LE SORT D'UNE LIGNE SE TIRE D'ICI. Une pièce sortie garde sa ligne tant
 * qu'un set la cite ; dès qu'aucun ne la cite plus, sa ligne part. Les gestes
 * qui défont une citation (ôter, remplacer, supprimer le set) le font donc
 * eux-mêmes, par une requête conditionnelle.
 *
 * UNE LIGNE « SORTIE » NE PROUVE RIEN : la pièce a pu être vendue, échangée,
 * détruite, ou recréée sous un autre `unique_id`. Un set qui en cite une reste
 * entier : chaque geste traite ce qu'il trouve et compte le reste.
 *
 * Tous les gestes exigent le verrou, comme ceux des pièces.
 */
#define ARMORY_SET_NAME_LENGTH 24 ///< octets d'UTF-8, terminateur non compris
#define ARMORY_SET_LAYERS 2
#define ARMORY_SET_PLACES 10
#define ARMORY_SET_SLOTS ( ARMORY_SET_LAYERS * ARMORY_SET_PLACES )
#define ARMORY_SET_NO_JOB 0xFFFF ///< le set n'est fait pour aucun job

/// Le genre d'un set, et le numéro d'un étage. Écrit tel quel en base.
enum e_armory_set_kind : uint8 {
	ARMORY_SET_GENERAL = 0,
	ARMORY_SET_COSTUME = 1,
};

/// Une ligne de `armory_set` et ses places.
struct s_armory_set {
	uint16 set_no;
	uint8 kind;   ///< e_armory_set_kind
	uint16 order; ///< le rang dans la grille
	uint16 job;   ///< la classe pour laquelle il a été photographié, ARMORY_SET_NO_JOB sinon
	char name[ARMORY_SET_NAME_LENGTH + 1];
	uint32 pieces[ARMORY_SET_SLOTS]; ///< le numéro de la pièce de chaque place, 0 : libre
};

/// Ce qu'un geste de set a changé dans la table des pièces, relu en base après
/// le geste : l'appelant le dit au client.
struct s_armory_set_changes {
	std::vector<s_armory_piece> pieces; ///< les lignes ajoutées ou changées
	std::vector<uint32> gone;           ///< les numéros dont la ligne est partie
	uint16 moved = 0;                   ///< les pièces que le geste a déplacées ou habillées
	uint16 left = 0;                    ///< les pièces du set que le geste a laissées : absentes, refusées
};

/// Lit tous les sets du compte Moonlight de la session, par rang puis numéro.
/// Ne demande pas le verrou.
e_armory_result armory_set_list( map_session_data* sd, std::vector<s_armory_set>& sets );

/**
 * Crée un set. `raw_name` porte ARMORY_SET_NAME_LENGTH octets au plus, sans
 * terminateur obligatoire.
 *
 * @param from_worn photographie ce que le personnage porte, sans rien
 *   déplacer : chaque pièce portée que l'armurerie accepterait reçoit une ligne
 *   « sortie » si elle n'en a pas, et tient sa place dans le set. Un set
 *   Costume ne photographie que l'étage Costume. Une pièce que l'armurerie
 *   refuse (location, pièce liée) n'entre pas dans le set et se compte dans
 *   `changes.left`.
 * @param set reçoit le set tel qu'il est en base
 */
e_armory_result armory_set_create( map_session_data* sd, const char* raw_name, size_t raw_name_len, uint8 kind, bool from_worn, s_armory_set& set, s_armory_set_changes& changes );

e_armory_result armory_set_rename( map_session_data* sd, uint16 set_no, const char* raw_name, size_t raw_name_len, s_armory_set& set );

/// Supprime le set. Aucune pièce ne disparaît ; une pièce SORTIE qu'il était
/// seul à citer perd sa ligne (`changes.gone`).
e_armory_result armory_set_delete( map_session_data* sd, uint16 set_no, s_armory_set_changes& changes );

/**
 * Pose la pièce `piece_no` à la place `slot` du set, ou libère la place si
 * `piece_no` vaut 0. La pièce doit se porter à cette place (fiche de l'objet) ;
 * elle quitte toute autre place du même set.
 */
e_armory_result armory_set_place( map_session_data* sd, uint16 set_no, uint8 slot, uint32 piece_no, s_armory_set& set, s_armory_set_changes& changes );

/**
 * Prend le set : ses pièces RANGÉES vont au sac.
 *
 * D'UN BLOC : si les cases libres ou le poids manquent pour toutes, rien ne
 * bouge (ARMORY_INVENTORY_FULL, ARMORY_OVERWEIGHT). Une pièce déjà sortie
 * n'empêche rien : elle se compte dans `changes.left` si elle n'est pas dans
 * le sac de la session.
 */
e_armory_result armory_set_take( map_session_data* sd, uint16 set_no, s_armory_set_changes& changes );

/**
 * Prend le set et le porte : les pièces rangées que le personnage peut porter
 * vont au sac, puis toutes celles du sac sont enfilées, chacune à sa place.
 *
 * Même refus d'un bloc que armory_set_take(), et ARMORY_EQUIP_LOCKED si le
 * personnage ne peut pas changer d'équipement. Une pièce absente, non portable
 * ou refusée par le personnage n'empêche pas de porter le reste.
 *
 * @param store_replaced les pièces que le set a fait retirer vont à
 *   l'armurerie si elle les accepte ; sinon elles restent au sac
 */
e_armory_result armory_set_wear( map_session_data* sd, uint16 set_no, bool store_replaced, s_armory_set_changes& changes );

/// Range ce que la session a du set : les pièces portées et celles du sac.
/// ARMORY_EQUIP_LOCKED, sans rien ranger, si l'une est portée et ne peut pas
/// être retirée.
e_armory_result armory_set_store( map_session_data* sd, uint16 set_no, s_armory_set_changes& changes );

#endif /* ARMORY_HPP */
