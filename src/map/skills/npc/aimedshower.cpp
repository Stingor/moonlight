// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "aimedshower.hpp"

#include "map/clif.hpp"
#include "map/map.hpp"
#include "map/status.hpp"

SkillNpcMarkedShower::SkillNpcMarkedShower(e_skill skill_id) : SkillImpl(skill_id) {
}

void SkillNpcMarkedShower::castendNoDamageId(block_list *src, block_list *target, uint16 skill_lv, t_tick tick, int32& flag) const {
	clif_skill_nodamage(src, *src, getSkillId(), skill_lv);
	map_foreachinallrange(skill_area_sub, src, skill_get_splash(getSkillId(), skill_lv), BL_CHAR,
		src, getSkillId(), skill_lv, tick, flag | BCT_ENEMY | SD_SPLASH | 1, skill_castend_damage_id);
}

void SkillNpcMarkedShower::castendDamageId(block_list *src, block_list *target, uint16 skill_lv, t_tick tick, int32& flag) const {
	status_change* tsc = status_get_sc(target);

	// Seules les cibles marquees par Target Marker sont touchees.
	if (tsc == nullptr || tsc->getSCE(SC_TARGET_MARKER) == nullptr)
		return;
	status_change_end(target, SC_TARGET_MARKER);
	skill_attack(skill_get_type(getSkillId()), src, src, target, getSkillId(), skill_lv, tick, flag);
}

void SkillNpcMarkedShower::calculateSkillRatio(const Damage* wd, const block_list* src, const block_list* target, uint16 skill_lv, int32& base_skillratio, int32 mflag) const {
	// Ratio non publie par Gravity : 4000 % + 200 % par niveau (patnawa).
	base_skillratio += 3900 + 200 * skill_lv;
}
