// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

// [Stingor] La garde-robe : porter un look débloqué de la collection, sans
// l'objet (lot 27).

#ifndef ARMORY_WARDROBE_HPP
#define ARMORY_WARDROBE_HPP

#include <vector>

#include <common/cbasetypes.hpp>
#include <common/mmo.hpp> // t_itemid

#include "armory.hpp" // e_armory_result, s_armory_look

class map_session_data;

/**
 * ── LA GARDE-ROBE ───────────────────────────────────────────────────────────
 *
 * Un personnage porte un look débloqué à une PLACE de costume : coiffe haute,
 * du milieu ou du bas, ou cape. Le look est un costume sans objet : il se pose
 * dans le bloc des costumes de pc_set_costume_view, au-dessus d'un vrai
 * costume de la même place, et s'efface comme eux sur une carte sans costume
 * ou quand le joueur masque les costumes. Les autres joueurs et l'écran de
 * sélection le voient par les trames habituelles.
 *
 *   - Ce qu'il porte : l'apparence, l'effet de chapeau et le statut
 *     d'affichage du représentant. JAMAIS de bonus.
 *   - La place : un look de coiffe se porte à un étage qu'un de ses costumes
 *     permet ; une cape, en cape. Un look sans sprite ne se porte pas.
 *   - Le job : un de ses costumes doit permettre le job du personnage. Jugé
 *     au port, et rejugé à l'affichage : un look devenu interdit reste porté,
 *     mais ne se montre pas.
 *   - Le styliste : une seule vérité par place, le dernier geste l'emporte.
 *     Porter un look efface le transmog de la place ; un transmog posé efface
 *     le look (armorylook_transmog).
 *
 * L'état se garde par PERSONNAGE dans `armory_look_worn`
 * (sql-files/armory_wardrobe.sql) et se relit au chargement. Sans la table,
 * sans la colonne `armory_look.bound_unique_id` ou sans droit d'y écrire, la
 * garde-robe est FERMÉE pour la séance, déblocage compris : la règle 41 vaut 0.
 */

/// Les places d'un look, telles que le fil les dit : le rang du bit
/// d'emplacement, comme l'étage Costume des sets. ⚠ Valeurs sur le fil.
enum e_armory_wardrobe_place : uint8 {
	ARMORY_WARDROBE_PLACE_LOW = 0,     ///< coiffe du bas
	ARMORY_WARDROBE_PLACE_GARMENT = 2, ///< cape
	ARMORY_WARDROBE_PLACE_TOP = 8,     ///< coiffe haute
	ARMORY_WARDROBE_PLACE_MID = 9,     ///< coiffe du milieu
};

/// Les places, rangées dans l'ordre croissant de leur numéro sur le fil.
enum e_armory_wardrobe_slot : uint8 {
	ARMORY_WARDROBE_LOW,
	ARMORY_WARDROBE_GARMENT,
	ARMORY_WARDROBE_TOP,
	ARMORY_WARDROBE_MID,
	ARMORY_WARDROBE_SLOTS,
};

/// Une place de l'état porté, telle que le 0x0F88 la dit.
struct s_armory_worn_place {
	uint8 place;        ///< e_armory_wardrobe_place
	t_itemid nameid;    ///< le représentant du look porté ; 0 : aucun
	uint32 transmog;    ///< la vue que le styliste pose à cette place ; 0 : aucune
	bool hidden_job;    ///< le look est retenu, mais le job ne le permet plus

	bool operator==( const s_armory_worn_place& other ) const {
		return place == other.place && nameid == other.nameid && transmog == other.transmog && hidden_job == other.hidden_job;
	}
};

/// Lit au démarrage si la garde-robe peut servir : ses tables, ses colonnes,
/// ses droits. Après armory_look_init.
void armory_wardrobe_init( void );

/// La garde-robe est-elle ouverte pour la séance ? La collection doit l'être.
bool armory_wardrobe_enabled( void );

/// Relit les looks que porte le personnage. Au chargement, avant sa première
/// vue ; une lecture en échec le laisse sans look.
void armory_wardrobe_load( map_session_data* sd );

/// Pose dans la vue les looks portés et visibles. Appelé par
/// pc_set_costume_view après les vrais costumes, avant les `setlook`.
/// @param costumes_shown la carte et le réglage du joueur montrent les costumes
void armory_wardrobe_apply_view( map_session_data* sd, bool costumes_shown );

/**
 * La vue vient d'être recalculée : les effets et statuts des looks montrés
 * suivent, et le client qui lit la garde-robe reçoit l'état porté s'il a
 * changé. Appelé à la fin de pc_set_costume_view.
 */
void armory_wardrobe_view_changed( map_session_data* sd );

/// Les scripts de retrait d'un objet viennent de passer : un effet ou un statut
/// qu'ils ont ôté et qu'un look montré porte revient.
void armory_wardrobe_unequipped( map_session_data* sd );

/// Ce look se porte-t-il à cette place ?
bool armory_wardrobe_fits( const s_armory_look& look, e_armory_wardrobe_slot slot );

/// Un des costumes du look permet-il le job du personnage ?
bool armory_wardrobe_job_allows( const map_session_data* sd, const s_armory_look& look );

/**
 * Les refus communs aux trois commandes de la garde-robe, dans l'ordre :
 * UNAVAILABLE (fermée), NO_ACCOUNT, NOT_OPEN, puis FAIL pour une session qui
 * n'a pas annoncé la garde-robe.
 */
e_armory_result armory_wardrobe_guard( const map_session_data* sd );

/// La place d'un numéro du fil ; faux pour un numéro qui n'en est pas une.
bool armory_wardrobe_slot_of( uint32 place, e_armory_wardrobe_slot& slot );

/**
 * Porte un look à une place. La session doit tenir l'armurerie.
 *
 * Refus, dans l'ordre : ceux de la garde (armory_wardrobe_guard), BAD_PLACE (place),
 * LOOK_NOT_IN_ALBUM, LOOK_NOT_ACQUIRED, BAD_PLACE (le look ne s'y porte pas),
 * LOOK_JOB ; FAIL pour la base.
 *
 * @param worn reçoit le représentant du look dès que `nameid` est d'un look
 *   de l'album, 0 sinon
 * @param changed vrai si la place a changé
 */
e_armory_result armory_wardrobe_wear( map_session_data* sd, uint32 place, t_itemid nameid, t_itemid& worn, bool& changed );

/**
 * Ôte le look d'une place. Refus : ceux de la garde (armory_wardrobe_guard),
 * BAD_PLACE ; FAIL pour la base. Le transmog du styliste n'est pas touché.
 * @param changed vrai si la place portait un look
 */
e_armory_result armory_wardrobe_remove( map_session_data* sd, uint32 place, bool& changed );

/**
 * Le styliste vient de changer le transmog d'un étage (`TransmogTop`,
 * `TransmogMid` ou `TransmogLow`) : un transmog posé efface le look de
 * l'étage ; un étage sans transmog perd le `setlook` que le styliste pose,
 * et montre de nouveau son équipement, son costume ou son look. Puis la vue
 * se recalcule.
 * @param equip_index EQI_HEAD_TOP, EQI_HEAD_MID ou EQI_HEAD_LOW
 * @return faux pour un autre emplacement
 */
bool armory_wardrobe_transmog_changed( map_session_data* sd, int32 equip_index );

/// L'état porté du personnage, par place croissante : chaque place qui a un
/// look ou un transmog.
void armory_wardrobe_state( map_session_data* sd, std::vector<s_armory_worn_place>& places );

/// Le client lit désormais la garde-robe : il recevra l'état porté au prochain
/// envoi, même inchangé.
void armory_wardrobe_announced( map_session_data* sd );

/// La base d'objets vient de se recharger : les effets et statuts des looks se
/// relisent à leur prochain usage.
void armory_wardrobe_item_db_reloaded( void );

#endif /* ARMORY_WARDROBE_HPP */
