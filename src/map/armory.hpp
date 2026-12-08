// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#ifndef ARMORY_HPP
#define ARMORY_HPP

#include <string>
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
 * ── LE TRANSIT ──────────────────────────────────────────────────────────────
 *
 * La table est écrite tout de suite ; le sac n'est sûr qu'une fois écrit par le
 * char-server. Entre les deux, la ligne est EN TRANSIT : elle dit « cette pièce
 * est au sac de tel personnage OU à l'armurerie, et c'est son sac SAUVEGARDÉ
 * qui tranche ». Tant qu'elle l'est, la pièce n'est ni retirable ni posable par
 * un autre, et les autres comptes de jeu la voient « ailleurs ».
 *
 *   - Le geste écrit la ligne en transit au lieu de l'écrire rangée ou sortie :
 *     aucune écriture de plus.
 *   - Le transit se LÈVE quand le char-server accuse la sauvegarde du sac qui
 *     porte le mouvement (armory_on_inventory_save_acked) : UNE écriture pour
 *     toutes les pièces du geste.
 *   - Un transit que personne n'a levé (map-server arrêté avant l'accusé) se
 *     RÉSOUT au chargement du personnage, avant que son sac lui soit donné
 *     (armory_on_inventory_loading) : la pièce y est, la ligne devient sortie ;
 *     elle n'y est pas, la ligne devient rangée. C'est le seul instant où la
 *     question tranche : plus tard, la pièce a pu partir par un échange.
 *   - Pour la même raison, une pièce en transit qui quitte le sac par une autre
 *     voie que l'armurerie fait lever son transit AVANT de partir
 *     (armory_on_item_leaving) : une ligne en transit dit toujours vrai de « au
 *     sac ou à l'armurerie ».
 *   - Une ligne en transit que la mémoire ne porte pas se résout TOUJOURS au
 *     prochain chargement de son personnage, ligne par ligne : aucun
 *     personnage n'entre en jeu avec une ligne en transit à son nom. Celle qui
 *     ne peut pas se résoudre (son identifiant est au sac sur un autre objet)
 *     est écrite À TRANCHER (ARMORY_PIECE_HELD_*) : son personnage va jouer, et
 *     son sac ne tranchera plus jamais. Seul le staff la tranche
 *     (armory_staff_settle). C'est la base qui le dit, pas une date.
 *
 * ── CE QUI VIENT D'ENTRER AU SAC ────────────────────────────────────────────
 *
 * « Son sac sauvegardé tranche » ne vaut que si la pièce y est, sous son
 * identifiant, AVANT que la ligne s'écrive.
 *
 *   - Une pièce SANS identifiant n'entre pas (ARMORY_NO_UNIQUE_ID) : son sac
 *     sauvegardé la porterait sous l'identifiant 0, et rien ne dirait que
 *     c'est elle. L'armurerie n'en pose aucun.
 *   - Une pièce reçue depuis la dernière sauvegarde accusée — échange,
 *     storage, chariot, butin — n'est en base nulle part, ou ailleurs : si la
 *     sauvegarde du dépôt se perd, le sac relu ne la porte pas, et la ligne
 *     passerait « rangée » d'une pièce qui existe encore. Tout objet
 *     d'équipement qui entre au sac par une autre voie que l'armurerie
 *     (armory_on_item_entering) rend le sac NON SAUVEGARDÉ jusqu'à l'accusé
 *     d'une sauvegarde partie après lui.
 *   - Aucun dépôt n'écrit de ligne tant que le sac de la session n'est pas
 *     sauvegardé : il demande la sauvegarde et refuse (ARMORY_UNAVAILABLE).
 *   - Le paquet du client n'en voit rien : un geste qui range ATTEND l'accusé
 *     avant de s'exécuter (armory_bag_ready, clif_moonlight_armory_replay), et les
 *     commandes qui le suivent attendent derrière lui. Le refus ne se voit que
 *     si l'accusé tarde au-delà d'une borne.
 *   - Une pièce reprise ne compte pas : sa ligne, en transit, est l'endroit où
 *     elle est en base.
 *
 * Le personnage qui porte le transit enchaîne ses propres gestes sans attendre :
 * il range ce qu'il vient de reprendre, reprend ce qu'il vient de ranger. Cela
 * ne vaut que pour un transit que la mémoire du map-server porte : une ligne
 * en transit que rien ne porte n'est à personne, son personnage compris.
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
	ARMORY_PIECE_STORED = 0,   ///< rangée : la ligne EST la pièce
	ARMORY_PIECE_OUT = 1,      ///< sortie : la pièce est dans un sac, la ligne garde sa place
	ARMORY_PIECE_LEAVING = 2,  ///< en transit, reprise : au sac de `holder_char` dès que sa sauvegarde est accusée
	ARMORY_PIECE_ENTERING = 3, ///< en transit, rangée : hors du sac de `holder_char` dès que sa sauvegarde est accusée
	ARMORY_PIECE_HELD_LEAVING = 4,  ///< reprise À TRANCHER : son transit n'a pas pu se résoudre, aucun sac ne tranche plus
	ARMORY_PIECE_HELD_ENTERING = 5, ///< rangée À TRANCHER : de même
};

/// La ligne est-elle en transit ? Le sac sauvegardé de `holder_char` tranche,
/// à l'accusé de sa sauvegarde ou à son prochain chargement.
inline bool armory_in_transit( e_armory_piece_state state ){
	return state == ARMORY_PIECE_LEAVING || state == ARMORY_PIECE_ENTERING;
}

/// La ligne est-elle laissée à trancher ? Rien ne la rejuge : seul le staff.
inline bool armory_is_held( e_armory_piece_state state ){
	return state == ARMORY_PIECE_HELD_LEAVING || state == ARMORY_PIECE_HELD_ENTERING;
}

/// La ligne ne dit-elle ni « rangée » ni « sortie » ?
inline bool armory_is_unsettled( e_armory_piece_state state ){
	return armory_in_transit( state ) || armory_is_held( state );
}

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
	ARMORY_ITEM_GONE,      ///< l'objet n'existe plus dans la base d'objets, ou la place visée n'en tient plus : vide, hors du sac, vidée par un script
	ARMORY_UNAVAILABLE,    ///< le char-server est absent, ou le sac n'est pas sauvegardé : rien ne se range d'un sac qui n'est pas en base
	ARMORY_TOO_FAST,       ///< la commande dépasse la cadence de sa famille
	ARMORY_NOT_IN_BAG,     ///< la pièce sortie n'est pas dans le sac de la session
	ARMORY_ALREADY_STORED, ///< la pièce désignée par son numéro est déjà rangée
	ARMORY_EQUIP_LOCKED,   ///< le personnage ne peut pas changer d'équipement maintenant : mort, statut, blocage
	ARMORY_NO_SET,         ///< aucun set de ce numéro dans cette armurerie
	ARMORY_SETS_FULL,      ///< le plafond de sets est atteint
	ARMORY_BAD_NAME,       ///< nom de set vide, mal formé ou porteur d'un caractère de contrôle
	ARMORY_BAD_PLACE,      ///< la place n'existe pas, ou la pièce ne s'y porte pas
	ARMORY_COSTUMES_FULL,  ///< le plafond de costumes est atteint
	ARMORY_SET_LOCKED,     ///< le set est verrouillé : ni ses places, ni son nom, ni sa suppression ne changent
	ARMORY_NO_UNIQUE_ID,   ///< la pièce n'a pas d'identifiant : rien ne la distinguerait d'un autre exemplaire
	ARMORY_LOOK_NOT_ACQUIRED, ///< le look n'est pas débloqué pour ce compte Moonlight
	ARMORY_LOOK_JOB,          ///< aucun costume du look ne permet le job du personnage
	ARMORY_LOOK_NOT_IN_ALBUM, ///< ce costume, ou celui de la pièce, n'est d'aucun look de la collection
	ARMORY_LOOK_ALREADY,      ///< ce look est déjà débloqué : la pièce n'est pas liée
};

/**
 * ── LES DEUX FAMILLES ───────────────────────────────────────────────────────
 *
 * Les costumes ont leur propre plafond (armory_max_costumes), pour qu'un
 * collectionneur ne prenne pas la place de son équipement : armory_max_pieces
 * ne compte que ce qui n'est pas un costume. Chaque ligne porte sa famille
 * (colonne `costume`), écrite avec l'objet et relue au démarrage contre la base
 * d'objets : c'est elle que comptent les plafonds, dans la requête même qui
 * fait entrer une ligne.
 *
 * Un geste qui fait entrer les deux familles juge chacune sous son plafond :
 * l'une pleine n'arrête pas l'autre. Son verdict dit ARMORY_FULL si une pièce
 * a buté sur le plafond des pièces, sinon ARMORY_COSTUMES_FULL si un costume a
 * buté sur le sien. Seule la photographie d'un set reste d'un bloc : une
 * famille pleine la refuse entière.
 */
enum e_armory_family : uint8 {
	ARMORY_FAMILY_PIECE = 0,   ///< tout ce qui n'est pas un costume
	ARMORY_FAMILY_COSTUME = 1, ///< écrit tel quel dans la colonne `costume`
	ARMORY_FAMILY_COUNT
};

/// Les plus hautes valeurs que la conf admet pour armory_max_pieces et
/// armory_max_costumes. Leur somme borne la liste qu'une ouverture envoie d'un
/// coup : clif.cpp vérifie qu'elle tient dans le tampon d'envoi.
#define ARMORY_MAX_PIECES_CEILING 5000
#define ARMORY_MAX_COSTUMES_CEILING 5000

struct item_data;

/// Un costume est une armure qui se porte à un emplacement de costume. C'est
/// la définition du plafond des costumes ET celle du catalogue des looks.
bool armory_is_costume( const struct item_data* id );
/// La famille d'un objet, lue dans la base d'objets ; un objet inconnu n'est
/// pas un costume.
e_armory_family armory_family_of( t_itemid nameid );
/// Le plafond de cette famille, tel que la conf le règle à l'instant.
uint32 armory_family_max( e_armory_family family );
/// Le verdict d'un geste que le plafond de cette famille arrête.
e_armory_result armory_family_full( e_armory_family family );

/// Une ligne de `armory_piece`.
struct s_armory_piece {
	uint32 piece_no;
	e_armory_piece_state state;
	/// L'objet. `amount` vaut 1 ; `equip`, `equipSwitch` et `expire_time` valent 0.
	struct item item;
	uint32 stored_by_account;
	uint32 stored_by_char;
	uint32 holder_account; ///< 0 tant qu'elle est rangée ; en transit, le compte du personnage dont le sac tranche
	uint32 holder_char;
	/// La famille que la ligne porte, celle que son plafond compte.
	e_armory_family family;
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
 * rencontrerait en la retirant à la main (ARMORY_EQUIP_LOCKED), et seulement
 * si elle peut entrer : un doublon ou le plafond la laissent portée. Une pièce sans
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
 * D'un lot : une lecture pour tout le sac, un numéro pour toutes les pièces
 * neuves et une écriture par famille qui en a, une écriture par pièce qui
 * revient à sa ligne.
 *
 * Une pièce refusée pour elle-même (un doublon) reste au sac sans arrêter le
 * lot ni compter dans `remaining`. Une pièce que le plafond de sa famille
 * retient reste au sac, compte dans `remaining` sans prendre de place dans le
 * lot, et rend ARMORY_FULL ou ARMORY_COSTUMES_FULL : l'autre famille se range
 * quand même. Une ligne que la base écarte sans que ce soit un doublon ni le
 * plafond rend ARMORY_FAIL et laisse une anomalie au journal.
 *
 * @param stored reçoit les lignes des pièces rangées
 * @param remaining reçoit le nombre de pièces acceptables restées au sac,
 *   celles que leur plafond retient comprises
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

/// Envoie le sac au char-server pour qu'il le range en base, et lie à cette
/// sauvegarde les transits que le geste vient de poser. Un appelant qui
/// enchaîne plusieurs gestes passe `save = false` et l'appelle une fois.
/// @param last faux : une autre sauvegarde du même geste suivra, et c'est elle
///   qui lèvera les transits posés jusque-là
void armory_save_inventory( map_session_data* sd, bool last = true );

/**
 * ── LES CROCHETS DU TRANSIT ─────────────────────────────────────────────────
 *
 * Les accusés du char-server arrivent dans l'ordre des envois, sur une seule
 * liaison, et ne nomment que le compte de jeu : tenir, par compte, la file des
 * personnages dont une sauvegarde du sac est partie dit laquelle un accusé
 * confirme. Un transit ne se lève qu'à l'accusé d'une sauvegarde de SON
 * personnage : celle d'un autre personnage du compte ne porte pas son sac.
 *
 * Cet état vit dans la mémoire du map-server : l'armurerie suppose qu'il n'y
 * en a qu'un.
 */
/// Lit en base les transits restés en plan : leurs personnages seront résolus à
/// leur chargement. Une lecture de la table entière, au démarrage seulement.
/// Table absente : l'armurerie est FERMÉE pour la séance (tout geste répond
/// ARMORY_UNAVAILABLE) et personne d'autre ne paie rien. Tout autre échec ARRÊTE
/// le map-server : démarrer sans connaître les transits donnerait des sacs qui
/// en avaient un à résoudre.
void do_init_armory( void );
/// Une sauvegarde du sac de ce personnage vient de partir au char-server.
void armory_on_inventory_save_sent( uint32 account_id, uint32 char_id );
/// Le char-server accuse la plus ancienne sauvegarde du sac de ce compte de jeu.
void armory_on_inventory_save_acked( uint32 account_id, bool success );
/// La liaison au char-server est perdue : aucun accusé en attente ne viendra.
void armory_on_charserver_disconnect( void );
/// La liaison est rétablie : les sacs dont un transit attend repartent.
void armory_on_charserver_ready( void );
/// Le sac sauvegardé du personnage arrive, avant d'être donné à la session :
/// ses transits restés en plan se résolvent contre lui. Faux si la base n'a pas
/// permis de les résoudre : le sac ne doit pas être donné, la question ne
/// trancherait plus rien ensuite.
bool armory_on_inventory_loading( map_session_data* sd, const struct s_storage& bag );
/// Un objet va quitter le sac de la session. Si son retrait est en transit et
/// qu'il part par une autre voie que l'armurerie, le transit est levé d'abord.
void armory_on_item_leaving( map_session_data* sd, const struct item& it );
/// L'objet de cette place vient d'entrer au sac de la session : un objet
/// d'équipement rend le sac non sauvegardé, sauf s'il sort de l'armurerie.
void armory_on_item_entering( map_session_data* sd, int16 inv_index );

/// Le sac de la session porte-t-il en base tout ce qui y est entré ? Un geste
/// qui range ne s'exécute que s'il le porte.
bool armory_bag_saved( const map_session_data* sd );
/// Avant un geste qui range : le sac est-il sauvegardé ? S'il ne l'est pas, la
/// sauvegarde qui le portera est demandée, et le geste doit attendre son accusé :
/// clif_moonlight_armory_replay() le rejoue alors.
bool armory_bag_ready( map_session_data* sd );
/// La pièce est-elle en transit pour la session : elle vient de la ranger ou de
/// la reprendre, et l'accusé de la sauvegarde n'est pas venu ? La levée du
/// transit rejoue les gestes qui attendent (clif_moonlight_armory_replay).
bool armory_piece_in_transit( const map_session_data* sd, uint32 piece_no );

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
	uint8 color;  ///< la marque du set dans la palette du client, 0 : aucune ; le serveur ne l'interprète pas
	bool locked;  ///< verrouillé : ni ses places, ni son nom, ni sa suppression ne changent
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
	uint16 replaced_kept = 0;           ///< SET_WEAR : toutes les pièces remplacées restées au sac
	e_armory_result replaced_result = ARMORY_OK; ///< SET_WEAR : ce qui les a retenues, ARMORY_OK si aucune ne l'est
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
 *   « sortie » si elle n'en a pas, d'un lot pour toutes, et tient sa place dans le set. Un set
 *   Costume ne photographie que l'étage Costume. Une pièce que l'armurerie
 *   refuse (location, pièce liée) n'entre pas dans le set et se compte dans
 *   `changes.left`.
 *
 * Le set et ses places s'écrivent en une transaction : un refus n'en laisse
 * rien, et les lignes que la photographie a fait naître repartent.
 * @param set reçoit le set tel qu'il est en base
 */
e_armory_result armory_set_create( map_session_data* sd, const char* raw_name, size_t raw_name_len, uint8 kind, bool from_worn, s_armory_set& set, s_armory_set_changes& changes );

e_armory_result armory_set_rename( map_session_data* sd, uint16 set_no, const char* raw_name, size_t raw_name_len, s_armory_set& set );

/// Supprime le set et ses places, d'une seule requête : il part entier ou il
/// reste entier. Aucune pièce ne disparaît ; une pièce SORTIE qu'il était seul
/// à citer perd sa ligne (`changes.gone`).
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
 * `changes.moved` compte une fois chaque pièce sortie de l'armurerie ou
 * enfilée ; `changes.left` les pièces du set que le geste n'a ni sorties ni
 * enfilées. Une pièce sortie que le personnage n'a pas pu enfiler est au sac :
 * elle est déplacée, pas laissée.
 *
 * @param store_replaced les pièces que le set a fait retirer vont à
 *   l'armurerie, d'un lot, si elle les accepte ; sinon elles restent au sac.
 *   `changes.replaced_kept` compte TOUTE pièce remplacée restée au sac, un
 *   exemplaire présent deux fois une seule fois. Une pièce favorite n'est pas
 *   proposée au rangement et ne compte pas : ni dans `replaced_kept`, ni dans
 *   `replaced_result`. `changes.replaced_result` dit ce
 *   qui les a retenues, n'importe quel e_armory_result sauf OK, dans cet
 *   ordre : ARMORY_FAIL (la base), puis le premier refus propre à une pièce,
 *   tel qu'un dépôt de cette pièce le rendrait (ARMORY_BOUND, ARMORY_RENTAL,
 *   ARMORY_DUPLICATE…), puis ARMORY_FULL, puis ARMORY_COSTUMES_FULL. Le set
 *   est porté quand même : le geste rend ARMORY_OK.
 */
e_armory_result armory_set_wear( map_session_data* sd, uint16 set_no, bool store_replaced, s_armory_set_changes& changes );

/// Range ce que la session a du set : les pièces portées et celles du sac.
/// ARMORY_EQUIP_LOCKED, sans rien ranger, si l'une est portée et ne peut pas
/// être retirée. Une pièce favorite du set se range aussi : le geste la nomme.
e_armory_result armory_set_store( map_session_data* sd, uint16 set_no, s_armory_set_changes& changes );

/**
 * Copie le set `source_no` sous un nouveau nom : le même genre, le même job,
 * les mêmes numéros de pièce à chaque place, au bout de la grille. Aucune
 * ligne de pièce ne naît : une pièce peut tenir une place dans plusieurs sets.
 * Une place dont la pièce est sortie, chez la session ou ailleurs, ou dont la
 * ligne a disparu se recopie telle quelle.
 *
 * Deux sets du même nom sont permis, comme pour armory_set_create(). Refus,
 * dans cet ordre : ceux du verrou (armory_gate), ARMORY_BAD_NAME,
 * ARMORY_NO_SET (la source n'existe pas), ARMORY_SETS_FULL (jugé de nouveau
 * dans la requête qui écrit le set), ARMORY_FAIL (la base). La copie et ses
 * places s'écrivent en une transaction : un refus ne laisse aucun set.
 *
 * @param set reçoit la copie telle qu'elle est écrite
 * @param placed reçoit le nombre de places tenues de la copie
 */
e_armory_result armory_set_copy( map_session_data* sd, uint16 source_no, const char* raw_name, size_t raw_name_len, s_armory_set& set, uint16& placed );

/**
 * Pose ou retire l'étoile de la pièce `piece_no`. L'étoile est le drapeau
 * `favorite` de l'objet : celui du sac (`inventory`.`favorite`) et du storage
 * (`storage`.`favorite`), que l'armurerie garde dans `armory_piece`.`favorite`.
 * Elle suit la pièce dans les deux sens : un dépôt l'écrit depuis le sac, un
 * retrait la rend au sac.
 *
 * - Pièce RANGÉE (ou que la session vient de ranger) : sa ligne change.
 * - Pièce SORTIE et au sac de la session : c'est l'objet du sac qui change,
 *   comme par le paquet 0x0907 ; `bag_index` reçoit sa place, et l'appelant
 *   le dit au client par 0x0908. ⚠ Ces deux paquets disent l'étoile À
 *   L'ENVERS : leur octet `favorite` vaut 0 pour une pièce étoilée.
 * - Pièce sortie ailleurs, ou à trancher : ARMORY_PIECE_AWAY. Sa ligne garde
 *   l'étoile qu'elle avait en sortant ; elle ne change pas.
 *
 * Une étoile ne déplace rien : ni un échange en cours (ARMORY_BUSY) ni
 * l'absence du char-server ne l'empêchent, comme pour 0x0907. Il faut tenir
 * l'armurerie (ARMORY_NOT_OPEN). Un numéro inconnu, ou celui d'une pièce
 * reprise que plus aucun set ne cite, rend ARMORY_NO_PIECE. Poser une étoile
 * déjà là rend ARMORY_OK, sans rien écrire.
 *
 * @param piece reçoit la ligne telle que la session la voit, l'étoile à jour
 * @param changed reçoit vrai si l'étoile a changé
 * @param bag_index reçoit la place du sac qui a changé, -1 si aucune
 */
e_armory_result armory_favorite( map_session_data* sd, uint32 piece_no, bool favorite, s_armory_piece& piece, bool& changed, int16& bag_index );

/**
 * ── LE VERROU D'UN SET, SA MARQUE ET SON RANG ───────────────────────────────
 *
 * Un set VERROUILLÉ garde ses places, son nom et son existence : SET_PLACE,
 * SET_CLEAR, SET_RENAME et SET_DELETE le refusent (ARMORY_SET_LOCKED), après
 * les refus du verrou de l'armurerie, du nom et du numéro. Le prendre, le
 * porter, le ranger, le copier, le marquer, le déplacer et le déverrouiller
 * restent permis. Une copie n'hérite pas du verrou ; elle garde la marque.
 *
 * La marque (`color`) est un octet que le serveur garde sans l'interpréter :
 * la palette est celle du client.
 *
 * Le rang (`sort_order`) ordonne la grille, le numéro départage. Un set neuf
 * prend son numéro pour rang ; déplacer un set renumérote tous les rangs de 1
 * à n. Un numéro neuf dépasse le nombre de sets : le set neuf va en fin de
 * grille, sauf quand le compteur saturé fait resservir un petit numéro.
 */

/// Pose la marque et le verrou du set. `changed` dit si la ligne a changé.
e_armory_result armory_set_style( map_session_data* sd, uint16 set_no, uint8 color, bool locked, s_armory_set& set, bool& changed );

/**
 * Place le set `set_no` juste avant le set `before_no`, ou en fin de grille si
 * `before_no` vaut 0, puis renumérote tous les rangs de 1 à n d'UNE requête :
 * tout l'ordre change, ou rien.
 *
 * @param moved reçoit chaque set dont le rang a changé, tel qu'il est désormais
 */
e_armory_result armory_set_move( map_session_data* sd, uint16 set_no, uint16 before_no, std::vector<s_armory_set>& moved );

/**
 * ── LES GESTES GROUPÉS ──────────────────────────────────────────────────────
 *
 * Reprendre ou ranger plusieurs pièces d'une commande : chaque pièce suit le
 * chemin du geste unitaire, ses refus compris, et le sac se sauvegarde une
 * fois à la fin. Une pièce faite reste faite : un refus plus loin ne défait
 * rien, comme une rafale de gestes unitaires.
 *
 * Un refus propre à la pièce (elle est absente, sortie, liée, en double, le
 * plafond de sa famille est plein…) passe à la suivante. Un refus du contexte
 * (verrou, échange, char-server absent, sac plein ou trop lourd, base en échec)
 * arrête le lot : la suite le rencontrerait aussi.
 */
struct s_armory_many_result {
	std::vector<s_armory_piece> changed; ///< les lignes ajoutées ou changées, dans l'ordre des gestes
	std::vector<uint32> gone;            ///< les numéros dont la ligne a quitté la liste
	uint16 done = 0;                     ///< les pièces faites
	uint16 first_refused = 0;            ///< le rang (1..n) de la première entrée refusée, 0 : aucune
	uint16 stopped_at = 0;               ///< le rang (1..n) de l'entrée dont le refus a arrêté le lot, 0 : aucun arrêt
	e_armory_result stop = ARMORY_OK;    ///< ce refus, OK sans arrêt
};

/// Le refus d'une pièce n'arrête-t-il que cette pièce ?
bool armory_refusal_is_per_piece( e_armory_result result );

/// Reprend les pièces `piece_nos`, dans l'ordre. Rend la première raison de refus.
e_armory_result armory_withdraw_many( map_session_data* sd, const std::vector<uint32>& piece_nos, s_armory_many_result& out );

/// Range les pièces des places `inv_indexes` du sac, dans l'ordre ; -1 désigne
/// une place hors du sac, refusée comme par armory_deposit().
e_armory_result armory_deposit_many( map_session_data* sd, const std::vector<int16>& inv_indexes, s_armory_many_result& out );

/**
 * ── LE JOURNAL LU PAR LE JOUEUR ─────────────────────────────────────────────
 *
 * Le joueur lit les lignes de SON compte Moonlight, de la plus récente à la
 * plus ancienne, par pages. Ne lui reviennent que ses gestes, les transits
 * résolus, et ce que le staff a déplacé dans son armurerie, sans le nom de qui
 * l'a fait. Les lectures du staff et les anomalies (doublons, états inconnus)
 * restent au staff.
 */
struct s_armory_log_entry {
	uint64 cursor;      ///< le numéro de la ligne : la page suivante part d'en dessous
	uint32 time;        ///< l'horodatage, en secondes Unix
	uint8 action;       ///< e_armory_log_action
	uint8 cause;        ///< le geste d'ensemble qui l'a portée, 0 : aucun
	uint32 piece_no;
	uint16 set_no;
	uint8 slot;
	int32 detail;
	uint32 amount;
	uint32 amount_left;
	struct item item;   ///< nameid, refine, enchantgrade, cartes et options ; le reste vaut 0
	char char_name[NAME_LENGTH];  ///< l'auteur ; vide pour un geste du staff
	char set_name[ARMORY_SET_NAME_LENGTH + 1];
	char set_name_was[ARMORY_SET_NAME_LENGTH + 1];
};

/**
 * Lit au plus `limit` lignes du journal du compte Moonlight de la session,
 * plus anciennes que `before` (0 : les plus récentes). Exige que la session
 * tienne l'armurerie.
 *
 * @param more reçoit vrai s'il reste des lignes plus anciennes
 */
e_armory_result armory_log_read( map_session_data* sd, uint64 before, uint16 limit, std::vector<s_armory_log_entry>& entries, bool& more );

/**
 * ── LE JOURNAL ──────────────────────────────────────────────────────────────
 *
 * Chaque mouvement laisse une ligne dans `armory_log` (sql-files/armory.sql) :
 * qui (compte Moonlight, compte de jeu, personnage et son nom), quel geste, sur
 * quelle pièce ou quel set.
 *
 *   - La ligne s'écrit APRÈS le mouvement réussi.
 *   - Un geste écrit toutes ses lignes d'UNE requête, à sa fin : un set pris
 *     donne une ligne par pièce et une ligne d'en-tête, d'un seul envoi.
 *   - Un échec du journal ne défait ni ne bloque rien : il se dit à la console.
 *   - Un refus ordinaire (sac plein, cadence, plafond) n'y entre pas. Une
 *     anomalie, si : elle demande qu'on la lise.
 *
 * Les valeurs sont STABLES : elles sont écrites en base.
 */
enum e_armory_log_action : uint8 {
	ARMORY_LOG_DEPOSIT = 1,         ///< une pièce est rangée ; `detail` 1 : elle revient à sa ligne
	ARMORY_LOG_WITHDRAW = 2,        ///< une pièce est reprise ; `detail` 1 : sa ligne reste, un set la cite
	ARMORY_LOG_RETURN_WAS = 3,      ///< ce qu'était une pièce qui revient MODIFIÉE ; la ligne DEPOSIT qui suit dit ce qu'elle est
	ARMORY_LOG_ROW_DROPPED = 4,     ///< la ligne d'une pièce sortie part : plus aucun set ne la cite
	ARMORY_LOG_REGISTERED = 5,      ///< une pièce portée reçoit une ligne « sortie », sans bouger (photographie)
	ARMORY_LOG_DEPOSIT_UNWORN = 6,  ///< un lot de « ranger l'équipement non porté » : `amount` rangées, `amount_left` restées
	ARMORY_LOG_LOOK = 7,            ///< la pièce rangée a ouvert un look de la collection ; `detail` : l'objet qui représente le look. L'action n'est plus écrite ; des lignes anciennes la portent
	ARMORY_LOG_FAVORITE = 8,        ///< l'étoile d'une pièce change ; `amount` 1 posée, 0 retirée ; `detail` 1 : la pièce est au sac de l'auteur
	ARMORY_LOG_LOOK_UNLOCK = 9,     ///< la pièce rangée est liée au compte et débloque son look ; `detail` : l'objet qui représente le look
	ARMORY_LOG_SET_CREATE = 10,     ///< `detail` : le genre, + 256 si photographié ; `amount` places tenues
	ARMORY_LOG_SET_RENAME = 11,     ///< `set_name` le nouveau nom, `set_name_was` l'ancien
	ARMORY_LOG_SET_DELETE = 12,
	ARMORY_LOG_SET_PLACE = 13,      ///< `slot`, la pièce posée ; `detail` : le numéro de la pièce qu'elle remplace
	ARMORY_LOG_SET_CLEAR = 14,      ///< `slot`, la pièce ôtée
	ARMORY_LOG_SET_TAKE = 15,       ///< en-tête : `amount` pièces déplacées, `amount_left` laissées
	ARMORY_LOG_SET_WEAR = 16,       ///< en-tête ; `detail` 1 : « ranger ce que je retire »
	ARMORY_LOG_SET_STORE = 17,      ///< en-tête
	ARMORY_LOG_SET_COPY = 18,       ///< `set_no` et `set_name` la copie ; `detail` : le set copié ; `amount` places recopiées
	ARMORY_LOG_DEPOSIT_MANY = 50,   ///< en-tête d'un dépôt groupé : `amount` rangées, `amount_left` non faites
	ARMORY_LOG_WITHDRAW_MANY = 51,  ///< en-tête d'un retrait groupé : `amount` reprises, `amount_left` non faites
	ARMORY_LOG_SET_STYLE = 52,      ///< `detail` : la marque ; `amount` 1 verrouillé, 0 non ; `amount_left` : la marque d'avant, + 256 s'il était verrouillé
	ARMORY_LOG_SET_MOVE = 53,       ///< le set déplacé ; `detail` : le set devant lequel il va, 0 en fin ; `amount` sets renumérotés
	ARMORY_LOG_STAFF_LIST = 20,     ///< le staff lit l'armurerie d'un joueur ; `amount` pièces, `amount_left` sets
	ARMORY_LOG_STAFF_LOG = 21,      ///< le staff lit le journal d'un joueur ; `amount` lignes
	ARMORY_LOG_STAFF_RESTORE = 22,  ///< en-tête : le staff rend au storage `amount` pièces, `amount_left` restent
	ARMORY_LOG_STAFF_RESTORED = 23, ///< une pièce rendue au storage du compte de jeu `target_account_id`
	ARMORY_LOG_STAFF_TRANSITS = 24, ///< le staff lit les transits d'un joueur ; `amount` lignes, `amount_left` personnages réarmés
	ARMORY_LOG_STAFF_SETTLE = 25,   ///< le staff tranche un transit ; `amount` 1 vers le sac, 0 vers l'armurerie ; `detail` : l'état qu'elle avait ; `target_*` : le personnage dont le sac tranchait
	ARMORY_LOG_STAFF_LOOKS = 26,    ///< le staff a rattrapé la collection de looks d'un compte Moonlight ; `amount` looks ouverts, `amount_left` lignes ajoutées. L'action n'est plus écrite ; des lignes anciennes la portent
	ARMORY_LOG_DUPLICATE_DEPOSIT = 30, ///< dépôt refusé : cet `unique_id` est déjà rangé ici
	ARMORY_LOG_STORED_AND_HELD = 31,   ///< rangée ET tenue par la session ; `detail` : e_armory_held
	ARMORY_LOG_UNKNOWN_STATE = 32,     ///< l'écriture a échoué et la ligne n'a pas pu être relue
	ARMORY_LOG_OUT_NOWHERE = 33,       ///< marquée sortie, et dans aucun sac
	ARMORY_LOG_BOTH_PLACES = 34,       ///< rangée et restée au sac : la ligne n'a pas pu être défaite
	ARMORY_LOG_HELD_TWIN = 36,         ///< refus sans alerte : l'objet porte l'identifiant d'une ligne à trancher, qui est un AUTRE objet — c'est lui qui l'a fait laisser au staff
	ARMORY_LOG_CHANGED_UNDER = 35,     ///< la ligne a changé entre sa lecture et son écriture
	ARMORY_LOG_TRANSIT_TO_BAG = 40,    ///< transit résolu au chargement : la pièce est au sac, la ligne est sortie ; `detail` : l'état qu'elle avait
	ARMORY_LOG_TRANSIT_TO_ARMORY = 41, ///< transit résolu au chargement : la pièce n'est pas au sac, la ligne est rangée ; `detail` : l'état qu'elle avait
	ARMORY_LOG_TRANSIT_EARLY = 42,     ///< transit levé avant l'accusé : la pièce reprise quittait le sac par une autre voie
	ARMORY_LOG_TRANSIT_STUCK = 43,     ///< transit écrit À TRANCHER au chargement : le sac porte cet identifiant sur un autre objet ; `detail` : l'état qu'il avait
};

/// Où la session tient déjà un exemplaire que l'armurerie dit rangé.
enum e_armory_held : uint8 {
	ARMORY_HELD_NOWHERE = 0,
	ARMORY_HELD_BAG = 1,
	ARMORY_HELD_CART = 2,
	ARMORY_HELD_STORAGE = 3,
};

/// Ce que la session tient en mémoire porte-t-il cet exemplaire ? Le sac, le
/// chariot, le coffre de compte et le coffre alternatif : ce qui se lit sans
/// requête. Les autres personnages, le coffre de guilde et le courrier ne se
/// lisent qu'en base, sans index sur `unique_id` : c'est le banc qui les compte.
e_armory_held armory_find_held( const map_session_data* sd, uint64 unique_id );

/// Consigne qu'une pièce RANGÉE est aussi tenue par la session : le signe d'une
/// duplication, vu en dressant la liste.
void armory_log_stored_and_held( map_session_data* sd, const s_armory_piece& piece, e_armory_held held );

/**
 * ── L'INSPECTION PAR LE STAFF ───────────────────────────────────────────────
 *
 * Quatre gestes, sur l'armurerie d'un AUTRE : la lire, lire son journal, lire
 * ses transits, et rendre au storage ce qu'elle range. Aucun ne passe par un paquet : ils ne se
 * joignent que par une commande que le groupe du staff autorise. Chacun laisse
 * sa ligne au journal, sous le compte Moonlight du joueur visé, avec le membre
 * du staff pour auteur.
 */
struct s_armory_staff_target {
	uint32 user_id;    ///< le compte Moonlight dont l'armurerie est visée
	uint32 account_id; ///< le compte de jeu du personnage nommé
	uint32 char_id;
	char name[NAME_LENGTH];
};

/// Retrouve un joueur par le nom d'un de ses personnages, en ligne ou non.
/// ARMORY_NO_PIECE si aucun personnage ne porte ce nom, ARMORY_NO_ACCOUNT si
/// son compte de jeu n'est lié à aucun compte Moonlight.
e_armory_result armory_staff_find( const char* char_name, s_armory_staff_target& target );

/// Lit les pièces et les sets du joueur visé.
/// @param holder_account reçoit le compte de jeu qui tient l'armurerie, 0 si personne
e_armory_result armory_staff_list( map_session_data* staff, const s_armory_staff_target& target,
	std::vector<s_armory_piece>& pieces, std::vector<s_armory_set>& sets, uint32& holder_account );

/// Lit les `limit` dernières lignes du journal du joueur visé, la plus récente
/// d'abord, chacune mise en une ligne de texte.
e_armory_result armory_staff_log( map_session_data* staff, const s_armory_staff_target& target, uint16 limit, std::vector<std::string>& lines );

/**
 * Lit les lignes EN TRANSIT du joueur visé, chacune mise en une ligne de texte :
 * son numéro, son sens, le personnage dont le sac tranche, et s'il existe
 * encore. Un transit dont le personnage a été supprimé ne se résoudra jamais
 * seul : c'est ici qu'il se voit.
 *
 * Lit aussi les lignes laissées à trancher. Une ligne en transit que la
 * mémoire ne connaît pas (écrite hors du map-server) est RÉARMÉE si son
 * personnage est hors ligne : elle se résoudra à son chargement, comme après
 * un démarrage.
 *
 * @param rearmed reçoit le nombre de personnages réarmés
 */
e_armory_result armory_staff_transits( map_session_data* staff, const s_armory_staff_target& target, std::vector<std::string>& lines, uint32& rearmed );

/**
 * Tranche à la main une ligne que rien ne résoudra : laissée à trancher, ou en
 * transit au nom d'un personnage supprimé. Vers le sac, la ligne dit « sortie »
 * chez le personnage qu'elle nommait, et se perd si aucun set ne la cite ; vers
 * l'armurerie, « rangée ». Rien n'est donné ni repris : le staff dit où la
 * pièce EST. Une ligne au journal, `ARMORY_LOG_STAFF_SETTLE`.
 *
 * Refusé, et `why` dit pourquoi :
 *   - ARMORY_BUSY : la ligne se lèvera ou se résoudra seule (un transit en
 *     mémoire la porte, ou elle attend le chargement de son personnage), ou
 *     une sauvegarde du sac de son compte de jeu est en vol ;
 *   - ARMORY_PIECE_AWAY : « rangée » est contredit — son identifiant existe
 *     encore hors de l'armurerie, sur QUELQUE OBJET que ce soit (une ligne à
 *     trancher naît justement quand il est passé sur un autre) : chez un
 *     joueur en jeu, ou dans un sac, un chariot, un coffre, un coffre de
 *     guilde, un courrier ou une enchère sauvegardés ;
 *   - ARMORY_UNAVAILABLE : le char-server est absent.
 * « Sortie » ne se contredit pas : cela dit seulement « pas à l'armurerie ».
 *
 * @return ARMORY_ALREADY_STORED ou ARMORY_PIECE_AWAY, `why` vide, si la ligne
 *         est déjà rangée ou sortie
 */
e_armory_result armory_staff_settle( map_session_data* staff, const s_armory_staff_target& target, uint32 piece_no, bool to_bag, std::string& why );

/**
 * Rend au storage du compte de jeu visé les pièces RANGÉES de son armurerie :
 * le retour en arrière du chantier. Une pièce qu'un set cite garde sa ligne,
 * marquée sortie ; les autres la perdent.
 *
 * Le storage s'écrit en base, d'UNE transaction avec l'armurerie : tout passe
 * ou rien ne bouge. Le compte de jeu visé doit donc être HORS LIGNE
 * (ARMORY_BUSY sinon : son storage en mémoire écraserait l'écriture), et
 * personne ne doit tenir l'armurerie (ARMORY_IN_USE).
 *
 * @param restored reçoit le nombre de pièces rendues
 * @param left reçoit le nombre de pièces restées à l'armurerie : rangées faute
 *   de place au storage, ou en transit
 */
e_armory_result armory_staff_restore( map_session_data* staff, const s_armory_staff_target& target, uint32& restored, uint32& left );

/**
 * ── LA COLLECTION DE LOOKS ──────────────────────────────────────────────────
 *
 * Un LOOK est une apparence de costume : une coiffe ou une cape, et son sprite.
 * Les costumes du même sprite ne font qu'UN look ; un costume sans sprite est
 * un look à lui seul. Le catalogue ne tient que ce que la boutique de votes
 * (`cash_shop_db`, tous onglets) permet d'obtenir :
 *
 *   - un look est un sprite qu'au moins un costume VENDU porte, et que le
 *     storage accepte (armory_is_costume) ;
 *   - un costume hors boutique au même sprite en est aussi : sa ligne compte ;
 *   - un costume au sprite non vendu n'est d'aucun look, et se range comme
 *     tout costume, sous le plafond des costumes ;
 *   - le représentant est le plus petit identifiant des costumes VENDUS du
 *     groupe : l'album montre un objet que la boutique propose.
 *
 * Le catalogue se bâtit UNE fois, après la base d'objets et la boutique, et
 * ne change plus de la séance : le rang d'un look part sur le fil et indexe
 * les acquis de chaque session. `@reloadcashdb` et `@reloaditemdb` ne le
 * refont pas ; un costume mis en boutique entre dans l'album au prochain
 * démarrage du map-server. Une ligne de `armory_look` dont le costume n'est
 * plus du catalogue reste en base, ni lue ni comptée, et revaut si son look
 * y revient.
 *
 * Un look acquis, ou DÉBLOQUÉ, l'est au compte Moonlight, pour toujours.
 *
 *   - La table `armory_look` (sql-files/armory_look.sql) tient une ligne par
 *     OBJET ; un look est acquis dès qu'un de ses objets a la sienne. La ligne
 *     ne se supprime jamais.
 *   - RANGER UN COSTUME N'OUVRE RIEN, par aucun geste du joueur : ni le dépôt
 *     d'une pièce, ni un lot, ni le rangement d'un set. Les lignes qui
 *     existent restent acquises.
 *   - Le seul geste qui ouvre un look est le DÉBLOCAGE (armory_look_unlock) :
 *     une pièce rangée se lie au compte, et sa ligne naît dans la même
 *     transaction. `bound_unique_id` dit quel exemplaire a payé le look ; 0
 *     pour une ligne d'avant le déblocage ou posée par une opération sur la base.
 *   - Le staff n'en ouvre pas : trancher qu'une pièce EST à l'armurerie
 *     (armory_staff_settle) n'écrit rien, et `@armoryadmin looks` refuse. Une
 *     ligne posée par une opération sur la base s'apprend à la prochaine
 *     relecture de la session.
 *   - Sans la table, la collection est FERMÉE pour la séance : rien ne
 *     s'annonce, et l'armurerie sert comme avant.
 *
 * Les succès du groupe AG_ARMORY_LOOK comptent les looks acquis.
 */
struct s_armory_look {
	t_itemid nameid; ///< l'objet qui représente le look : le plus petit identifiant des costumes vendus qui le partagent
	uint16 look;     ///< le numéro de sprite ; 0 : aucun
	bool garment;    ///< une cape ; sinon une coiffe
	/// Les étages de coiffe de ses costumes, réunis (EQP_COSTUME_HEAD_*) : un
	/// costume qui les porte tous se met à l'étage qu'on veut. 0 pour une cape.
	uint32 head_floors;
	/// Les costumes du look : le représentant et ceux du même sprite.
	std::vector<t_itemid> items;
};

/// La table `armory_look` existe-t-elle ? Lu au démarrage.
bool armory_look_enabled( void );

/// Les gestes de l'armurerie sont-ils ouverts pour la séance ? Faux si sa table
/// manque ou si le schéma des gestes est incomplet.
bool armory_gestures_open( void );

/// Le rang, dans le catalogue, du look de ce costume ; faux s'il n'est
/// d'aucun look de la collection.
bool armory_look_find( t_itemid nameid, uint32& rank );

/**
 * Débloque le look d'une pièce RANGÉE : la pièce se lie au compte de jeu
 * (BOUND_ACCOUNT) et la ligne du look naît, d'une transaction. La session doit
 * tenir l'armurerie.
 *
 * Refus, dans l'ordre : UNAVAILABLE, NO_ACCOUNT, NOT_OPEN, NO_PIECE,
 * PIECE_AWAY (sortie), LOOK_NOT_IN_ALBUM, BOUND (déjà liée, au compte compris),
 * RENTAL, LOOK_ALREADY ; FAIL pour la base. Un refus ne change rien.
 *
 * @param piece reçoit la ligne liée, telle que la session la voit
 */
e_armory_result armory_look_unlock( map_session_data* sd, uint32 piece_no, s_armory_piece& piece );

/// Tous les looks, par représentant croissant. Bâti une fois de la base
/// d'objets et de la boutique de votes, et gardé.
const std::vector<s_armory_look>& armory_look_catalog( void );

/// Relit en base les lignes du compte Moonlight de la session, et recompte ses
/// looks. Faux si la base n'a pas répondu : la session garde ce qu'elle savait.
bool armory_look_load( map_session_data* sd );

/// Relit la collection de la session, comme armory_look_load(), et garde les
/// looks qu'elle ne savait pas pour le prochain verdict de l'armurerie.
/// Faux si la base n'a pas répondu.
bool armory_look_relearn( map_session_data* sd );

/**
 * Le personnage est chargé. Ses succès sont arrivés avant ses statuts, et le
 * rattrapage de la connexion a lu le compteur des looks à leur arrivée : une
 * relecture qui l'a fait grandir depuis ne peut compter qu'ici.
 */
void armory_look_loaded( map_session_data* sd );

/// Pour chaque look du catalogue, à son rang : la session le sait-elle acquis ?
void armory_look_acquired( const map_session_data* sd, std::vector<bool>& acquired );

/**
 * La collection demandée par le client : la session doit tenir l'armurerie
 * (ARMORY_NOT_OPEN). Relit la base, note que la session connaît la
 * collection, et met ses succès à jour.
 */
e_armory_result armory_look_request( map_session_data* sd );

#endif /* ARMORY_HPP */
