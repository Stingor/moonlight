// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "lightningjudgement.hpp"

#include "map/clif.hpp"
#include "map/map.hpp"
#include "map/status.hpp"

SkillNpcLightningJudgement::SkillNpcLightningJudgement() : SkillImpl(NPC_LIGHTNING_JUDGEMENT) {
}

void SkillNpcLightningJudgement::castendNoDamageId(block_list *src, block_list *target, uint16 skill_lv, t_tick tick, int32& flag) const {
	clif_skill_nodamage(src, *src, getSkillId(), skill_lv);
	map_foreachinallrange(skill_area_sub, src, skill_get_splash(getSkillId(), skill_lv), BL_CHAR,
		src, getSkillId(), skill_lv, tick, flag | BCT_ENEMY | SD_SPLASH | 1, skill_castend_damage_id);
}

void SkillNpcLightningJudgement::castendDamageId(block_list *src, block_list *target, uint16 skill_lv, t_tick tick, int32& flag) const {
	skill_attack(skill_get_type(getSkillId()), src, src, target, getSkillId(), skill_lv, tick, flag);
}

void SkillNpcLightningJudgement::calculateSkillRatio(const Damage* wd, const block_list* src, const block_list* target, uint16 skill_lv, int32& base_skillratio, int32 mflag) const {
	// 2000 % + 200 % par niveau, 3000 % de plus sous Frost Storm (patnawa).
	base_skillratio += 1900 + 200 * skill_lv;

	const status_change* tsc = status_get_sc(target);

	if (tsc != nullptr && tsc->getSCE(SC_FROST_STORM) != nullptr)
		base_skillratio += 3000;
}
