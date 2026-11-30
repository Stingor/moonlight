// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "blockexplosion.hpp"

#include "map/clif.hpp"
#include "map/map.hpp"
#include "map/status.hpp"

SkillNpcBlockExplosion::SkillNpcBlockExplosion() : SkillImpl(NPC_BLOCK_EXPLOSION) {
}

void SkillNpcBlockExplosion::castendNoDamageId(block_list *src, block_list *target, uint16 skill_lv, t_tick tick, int32& flag) const {
	clif_skill_nodamage(src, *src, getSkillId(), skill_lv);
	map_foreachinallrange(skill_area_sub, src, skill_get_splash(getSkillId(), skill_lv), BL_CHAR,
		src, getSkillId(), skill_lv, tick, flag | BCT_ENEMY | SD_SPLASH | 1, skill_castend_damage_id);
}

void SkillNpcBlockExplosion::castendDamageId(block_list *src, block_list *target, uint16 skill_lv, t_tick tick, int32& flag) const {
	status_change* tsc = status_get_sc(target);

	// L'explosion consomme Block Seal : une cible non scellee ne risque rien.
	if (tsc == nullptr || tsc->getSCE(SC_BLOCK_SEAL) == nullptr)
		return;
	status_change_end(target, SC_BLOCK_SEAL);
	skill_attack(skill_get_type(getSkillId()), src, src, target, getSkillId(), skill_lv, tick, flag);
}

void SkillNpcBlockExplosion::calculateSkillRatio(const Damage* wd, const block_list* src, const block_list* target, uint16 skill_lv, int32& base_skillratio, int32 mflag) const {
	// 3000 % + 200 % par niveau (patnawa).
	base_skillratio += 2900 + 200 * skill_lv;
}
