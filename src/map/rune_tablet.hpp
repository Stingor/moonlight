// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#ifndef RUNE_TABLET_HPP
#define RUNE_TABLET_HPP

#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include <common/cbasetypes.hpp>
#include <common/database.hpp>
#include <common/mmo.hpp> // t_itemid

class map_session_data;
struct script_code;

/**
 * Les tablettes de runes [Stingor] - une progression hors équipement.
 *
 * On ACTIVE des runes en payant des matériaux d'épisode. Un ENSEMBLE activé donne
 * des bonus selon le nombre de ses runes actives, et se RAFFINE jusqu'à
 * RUNE_SET_MAX_LEVEL. Une rune peut servir plusieurs ensembles.
 *
 * ── L'IDENTITÉ ──────────────────────────────────────────────────────────────
 *
 * Runes, niveaux et récompenses sont au COMPTE MOONLIGHT (login.user_id), comme
 * l'album de cartes. L'ensemble ACTIF, un seul à la fois, est au PERSONNAGE :
 * c'est la variable permanente RUNE_TABLET_SET.
 *
 * ── LA VÉRITÉ EST EN BASE ───────────────────────────────────────────────────
 *
 * Un compte Moonlight peut avoir plusieurs comptes de jeu en ligne. Chaque
 * opération est donc UNE requête conditionnelle, dont le nombre de lignes
 * touchées décide ; les objets ne bougent qu'après ; puis toutes les sessions du
 * compte relisent leur état. Voir sql-files/rune_tablet.sql.
 *
 * Données : db/import/rune_*.yml, générées par tools/gen/gen_rune_db.py.
 */

/// Le raffinage s'arrête à +10 sur Moonlight, pour les ensembles comme pour l'équipement.
constexpr uint8 RUNE_SET_MAX_LEVEL = 10;
/// Les chances s'expriment sur cette base : 100 000 = 100 %.
constexpr uint32 RUNE_RATE_BASE = 100000;
/// Nombre de cartes d'un lot de décomposition.
constexpr uint32 RUNE_DECOMPOSE_BULK = 30;
/// 0 : l'ensemble est activé ; n : n + 1 runes actives ; le dernier : toutes ses runes.
constexpr uint8 RUNE_REWARD_SLOTS = 7;
/// Il faut autant de runes actives pour activer un ensemble : son premier bonus en demande deux.
constexpr size_t RUNE_SET_MIN_RUNES = 2;

enum e_rune_result : int8 {
	RUNE_OK = 0,
	RUNE_REFINE_FAILED, ///< l'essai de raffinage a échoué : matériaux perdus, chance augmentée
	RUNE_FAIL,          ///< demande invalide, ou base indisponible
	RUNE_NO_ACCOUNT,    ///< compte de jeu rattaché à aucun compte Moonlight
	RUNE_ALREADY,       ///< déjà activé
	RUNE_LOCKED,        ///< ensemble non activé, ou trop peu de runes
	RUNE_NO_MATERIAL,   ///< il manque des matériaux
	RUNE_MAX_LEVEL,
	RUNE_NO_ROOM,       ///< sac plein
	RUNE_BUSY,          ///< échange, boutique ou coffre ouvert
	RUNE_ALBUM_IN_USE,  ///< l'album est tenu par un autre compte de jeu
	RUNE_TOO_SOON,      ///< commande hors cadence : rien n'a été lu ni écrit
	RUNE_ALREADY_EQUIPPED, ///< une tablette est déjà active : la retirer d'abord
};

/// Les commandes de la fenêtre (CZ 0x0F93, PACKET_CZ_MOONLIGHT_RUNE_CMD).
enum e_rune_tablet_cmd : uint8 {
	RUNE_CMD_REFRESH = 0,  ///< relire l'état, ne rien modifier
	RUNE_CMD_ACTIVATE,     ///< arg = rune
	RUNE_CMD_SET_ACTIVATE, ///< arg = ensemble
	RUNE_CMD_REFINE,       ///< arg = ensemble
	RUNE_CMD_CLAIM,        ///< arg = ensemble, amount = case de la récompense
	RUNE_CMD_EQUIP,        ///< arg = ensemble, 0 pour retirer
	RUNE_CMD_DECOMPOSE,    ///< arg = carte, amount = nombre, album = provenance
	RUNE_CMD_ENGRAVE,      ///< ouvrir la gravure (item_reform) ; aucun argument
};

struct s_rune_cost {
	t_itemid nameid;
	uint32 amount;
};

struct s_rune_db {
	uint32 id;
	std::string name;
	std::vector<s_rune_cost> cost;
};

struct s_rune_set_level {
	uint32 rate = 0;      ///< chance du premier essai
	uint32 rate_gain = 0; ///< ce que chaque échec y ajoute, jusqu'à la réussite
	std::vector<s_rune_cost> cost;
};

/// Un bonus d'ensemble. La base donne un gabarit où {} vaut la valeur du niveau :
/// le texte montré au joueur et le script viennent du même nombre.
struct s_rune_set_bonus {
	uint8 runes = 0; ///< nombre de runes actives demandé
	std::string text;
	std::vector<int32> values;          ///< par niveau, 0 à RUNE_SET_MAX_LEVEL
	std::vector<script_code*> scripts;  ///< idem

	s_rune_set_bonus() = default;
	s_rune_set_bonus( const s_rune_set_bonus& ) = delete;
	s_rune_set_bonus& operator=( const s_rune_set_bonus& ) = delete;
	~s_rune_set_bonus();

	std::string describe( uint8 level ) const;
};

struct s_rune_set_db {
	uint32 id;
	std::string name;
	uint16 episode;
	std::vector<uint32> runes;
	std::vector<s_rune_cost> cost;
	std::map<uint8, s_rune_set_level> levels; ///< niveau VISÉ -> coût et chance
	std::vector<std::shared_ptr<s_rune_set_bonus>> bonuses;
	std::map<uint8, t_itemid> rewards;
};

struct s_rune_yield {
	t_itemid nameid;
	uint32 min;
	uint32 max;
	uint32 rate;
};

struct s_rune_decompose {
	uint32 id;
	std::vector<s_rune_yield> single;
	std::vector<s_rune_yield> bulk;
};

/// Ce que les bases de runes ont en commun : la lecture d'un coût.
template <typename datatype> class RuneYamlDatabase : public TypesafeYamlDatabase<uint32, datatype>{
protected:
	using TypesafeYamlDatabase<uint32, datatype>::TypesafeYamlDatabase;

	bool parseCost( const ryml::NodeRef& list, std::vector<s_rune_cost>& out );
};

class RuneDatabase : public RuneYamlDatabase<s_rune_db>{
public:
	RuneDatabase() : RuneYamlDatabase( "RUNE_DB", 1 ){
	}

	const std::string getDefaultLocation() override;
	uint64 parseBodyNode( const ryml::NodeRef& node ) override;
};

class RuneSetDatabase : public RuneYamlDatabase<s_rune_set_db>{
public:
	RuneSetDatabase() : RuneYamlDatabase( "RUNE_SET_DB", 1 ){
	}

	const std::string getDefaultLocation() override;
	uint64 parseBodyNode( const ryml::NodeRef& node ) override;
};

class RuneDecomposeDatabase : public TypesafeYamlDatabase<uint32, s_rune_decompose>{
private:
	std::map<t_itemid, uint32> recipe_of;

public:
	RuneDecomposeDatabase() : TypesafeYamlDatabase( "RUNE_DECOMPOSE_DB", 1 ){
	}

	const std::string getDefaultLocation() override;
	uint64 parseBodyNode( const ryml::NodeRef& node ) override;
	void clear() override;

	/// La recette d'une carte, ou nullptr si elle ne se décompose pas.
	std::shared_ptr<s_rune_decompose> of_item( t_itemid nameid );
};

extern RuneDatabase rune_db;
extern RuneSetDatabase rune_set_db;
extern RuneDecomposeDatabase rune_decompose_db;

struct s_rune_set_progress {
	uint8 level = 0;
	uint32 pity = 0;    ///< chance accumulée par les échecs au niveau courant
	uint32 rewards = 0; ///< un bit par récompense déjà remise
};

/// Le miroir en mémoire des lignes du compte, dans map_session_data.
struct s_rune_tablet {
	std::set<uint32> runes;
	std::map<uint32, s_rune_set_progress> sets; ///< présent = ensemble activé
	uint32 active = 0; ///< l'ensemble actif de ce personnage, 0 sans
};

struct s_rune_card {
	t_itemid nameid;
	uint32 amount;
};

/// À la connexion, une fois les variables du personnage reçues.
void rune_tablet_load( map_session_data* sd );

/// Combien de runes de cet ensemble sont actives.
size_t rune_set_active_runes( const map_session_data& sd, const s_rune_set_db& set );
/// La chance du prochain essai, sur RUNE_RATE_BASE. 0 au niveau maximum.
uint32 rune_set_chance( const map_session_data& sd, const s_rune_set_db& set );

e_rune_result rune_activate( map_session_data& sd, uint32 rune_id );
e_rune_result rune_set_activate( map_session_data& sd, uint32 set_id );
e_rune_result rune_set_refine( map_session_data& sd, uint32 set_id );
/// Remet la récompense de la case `slot`.
e_rune_result rune_set_claim( map_session_data& sd, uint32 set_id, uint32 slot );
/// Choisit la tablette active du personnage ; 0 n'en garde aucune.
e_rune_result rune_set_equip( map_session_data& sd, uint32 set_id );

/// Les cartes que le joueur peut décomposer, du sac ou de la réserve de l'album.
std::vector<s_rune_card> rune_decompose_list( map_session_data& sd, bool album );
/// Décompose `amount` cartes : par lots de RUNE_DECOMPOSE_BULK, puis une à une.
/// `gained`, facultatif, reçoit les objets rendus.
e_rune_result rune_decompose( map_session_data& sd, t_itemid nameid, uint32 amount, bool album, std::vector<s_rune_card>* gained = nullptr );

/// Ouvre la fenêtre de réforme sur les pièces à graver, que certaines runes demandent.
e_rune_result rune_engrave_open( map_session_data& sd );

/// Les scripts de la tablette active, pour status_calc_pc_sub.
std::vector<script_code*> rune_tablet_scripts( const map_session_data& sd );

/// Vrai si les tables des runes existent (sql-files/rune_tablet.sql).
bool rune_tablet_enabled( void );
void do_init_rune_tablet( void );
void do_final_rune_tablet( void );

#endif /* RUNE_TABLET_HPP */
