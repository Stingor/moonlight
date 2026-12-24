// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#ifndef ACHIEVEMENT_HPP
#define ACHIEVEMENT_HPP

#include <algorithm>
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include <common/mmo.hpp>
#include <common/database.hpp>
#include <common/db.hpp>

class map_session_data;
struct block_list;

enum e_achievement_group {
	AG_NONE = 0,
	AG_ADD_FRIEND,
	AG_ADVENTURE,
	AG_BABY,
	AG_BATTLE,
	AG_CHATTING,
	AG_CHATTING_COUNT,
	AG_CHATTING_CREATE,
	AG_CHATTING_DYING,
	AG_EAT,
	AG_GET_ITEM,
	AG_GET_ZENY,
	AG_GOAL_ACHIEVE,
	AG_GOAL_LEVEL,
	AG_GOAL_STATUS,
	AG_JOB_CHANGE,
	AG_MARRY,
	AG_PARTY,
	AG_ENCHANT_FAIL,
	AG_ENCHANT_SUCCESS,
	AG_SPEND_ZENY,
	AG_TAMING,
	/**
	 * [Stingor] Pochettes ouvertes dans l'ALBUM DE CARTES (card_album.hpp).
	 *
	 * 🔴 Ce groupe ne lit PAS l'argument de achievement_update_objective : il
	 * compte sd->card_album.size() lui-meme. C'est ce qui lui donne son
	 * rattrapage gratuit — la boucle de login d'intif_parse_achievements
	 * appelle chaque groupe avec zero argument, et celui-ci retrouve quand meme
	 * le vrai total. Indispensable ici : l'album est au COMPTE MOONLIGHT alors
	 * qu'un succes est au PERSONNAGE, donc un personnage neuf doit heriter des
	 * paliers deja payes sans qu'on lui refasse sacrifier quoi que ce soit.
	 */
	AG_CARD_ALBUM,
	/**
	 * [Stingor] Looks acquis dans la COLLECTION de l'armurerie (armory.hpp).
	 *
	 * Comme AG_CARD_ALBUM, ce groupe ne lit pas son argument : il compte
	 * sd->armory_look_count, que la collection tient au COMPTE MOONLIGHT. Le
	 * rattrapage de la connexion le donne donc a tout personnage du compte.
	 */
	AG_ARMORY_LOOK,
	AG_MAX
};

enum e_achievement_info {
	ACHIEVEINFO_COUNT1 = 1,
	ACHIEVEINFO_COUNT2,
	ACHIEVEINFO_COUNT3,
	ACHIEVEINFO_COUNT4,
	ACHIEVEINFO_COUNT5,
	ACHIEVEINFO_COUNT6,
	ACHIEVEINFO_COUNT7,
	ACHIEVEINFO_COUNT8,
	ACHIEVEINFO_COUNT9,
	ACHIEVEINFO_COUNT10,
	ACHIEVEINFO_COMPLETE,
	ACHIEVEINFO_COMPLETEDATE,
	ACHIEVEINFO_GOTREWARD,
	ACHIEVEINFO_LEVEL,
	ACHIEVEINFO_SCORE,
	ACHIEVEINFO_MAX,
};

// Bornes des ids de titre acceptes dans `Rewards: TitleId`. Elles doublent la
// table du client (`data/luafiles514/lua files/datainfo/titletable.lub`) : un id
// hors plage n'aurait aucun libelle a afficher.
//
// 🔴 Un TitleId hors plage ne fait PAS que perdre le titre : le lecteur YAML
// rend 0 sur ce noeud, donc le SUCCES ENTIER est jete au chargement. La panne se
// voit en jeu comme un palier qui ne se valide jamais, et sa seule trace est un
// avertissement dans la console du map-server au demarrage.
//
//   1000..1046  titres kRO (ROenglishRE)
//   1100..1105  titres du client -- album de cartes
//   1106..1110  titres du client -- collection de looks de l'armurerie
//   1111        titre du client -- niveau de succes 30
//
// Ajouter un titre maison = l'ecrire dans titletable.lub ET remonter TITLE_MAX.
enum e_title_table : uint16 {
	TITLE_NONE = 0,
	TITLE_BASE = 1000,
	TITLE_MAX = 1111,
};

struct achievement_target {
	int32 mob;
	int32 count;
};

struct s_achievement_db {
	uint32 achievement_id;
	std::string name;
	enum e_achievement_bound bound; // Whether progress is player- or account-bound
	enum e_achievement_group group;
	std::map<uint16, std::shared_ptr<achievement_target>> targets;
	std::vector<uint32> dependent_ids;
	struct script_code* condition;
	int16 mapindex;
	struct ach_reward {
		t_itemid nameid;
		uint16 amount;
		struct script_code *script;
		uint32 title_id;
		ach_reward();
		~ach_reward();
	} rewards;
	int32 score;
	int32 has_dependent; // Used for quick updating of achievements that depend on others - this is their ID

	s_achievement_db();
	~s_achievement_db();
};

class AchievementDatabase : public TypesafeYamlDatabase<uint32, s_achievement_db>{
private:
	std::vector<uint32> achievement_mobs; // Avoids checking achievements on every mob killed

public:
	AchievementDatabase() : TypesafeYamlDatabase( "ACHIEVEMENT_DB", 2 ){

	}

	void clear() override;
	const std::string getDefaultLocation() override;
	uint64 parseBodyNode( const ryml::NodeRef& node ) override;
	void loadingFinished() override;

	// Additional
	bool mobexists(uint32 mob_id);
};

extern AchievementDatabase achievement_db;

struct s_achievement_level{
	uint16 level;
	uint16 points;
};

class AchievementLevelDatabase : public TypesafeYamlDatabase<uint16, s_achievement_level>{
public:
	AchievementLevelDatabase() : TypesafeYamlDatabase( "ACHIEVEMENT_LEVEL_DB", 1 ){

	}

	const std::string getDefaultLocation() override;
	uint64 parseBodyNode( const ryml::NodeRef& node ) override;
};

extern AchievementLevelDatabase achievement_level_db;

// [Stingor] Succes de la cuisine, de la fabrication et des familiers, que le code
// fait avancer un par un avec achievement_advance (db/import/achievement_db.yml).
enum e_achievement_crafting : int32 {
	ACHIEVEMENT_FIRST_DISH = 220037,
	ACHIEVEMENT_DISHES_LEVEL_1 = 900401, // puis un par niveau de plat, jusqu'a 900410
	ACHIEVEMENT_FORGE_ANY = 900421,
	ACHIEVEMENT_FORGE_LEVEL_3_FIRST = 900422,
	ACHIEVEMENT_FORGE_LEVEL_3_LAST = 900423,
	ACHIEVEMENT_PHARMACY_FIRST = 900431,
	ACHIEVEMENT_PHARMACY_LAST = 900433,
	ACHIEVEMENT_PET_HATCH = 900441,
	ACHIEVEMENT_PET_FEED_FIRST = 900442,
	ACHIEVEMENT_PET_FEED_LAST = 900443,
	ACHIEVEMENT_PET_EVOLVE_FIRST = 900444,
	ACHIEVEMENT_PET_EVOLVE_LAST = 900446,
};

void achievement_get_reward(map_session_data *sd, int32 achievement_id, time_t rewarded);
struct achievement *achievement_add(map_session_data *sd, int32 achievement_id);
bool achievement_remove(map_session_data *sd, int32 achievement_id);
bool achievement_update_achievement(map_session_data *sd, int32 achievement_id, bool complete);
void achievement_check_reward( const map_session_data* sd, int32 achievement_id );
void achievement_free(map_session_data *sd);
int32 achievement_check_progress( const map_session_data* sd, int32 achievement_id, int32 type );
int32 *achievement_level(map_session_data *sd, bool flag);
bool achievement_check_condition(struct script_code* condition, map_session_data* sd);
void achievement_get_titles(uint32 char_id);
void achievement_update_objective(map_session_data *sd, enum e_achievement_group group, uint8 arg_count, ...);
void achievement_advance(map_session_data *sd, int32 achievement_id, uint16 objective, int32 amount);
int32 achievement_update_objective_sub(block_list *bl, va_list ap);
void achievement_read_db(void);
void achievement_db_reload(void);

void do_init_achievement(void);
void do_final_achievement(void);

#endif /* ACHIEVEMENT_HPP */
