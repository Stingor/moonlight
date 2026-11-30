// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "targetmarker.hpp"

#include "map/clif.hpp"
#include "map/map.hpp"
#include "map/status.hpp"

SkillNpcTargetMarker::SkillNpcTargetMarker() : SkillImpl(NPC_TARGET_MARKER) {
}

void SkillNpcTargetMarker::castendNoDamageId(block_list *src, block_list *target, uint16 skill_lv, t_tick tick, int32& flag) const {
	if (flag & 1) {
		status_change_start(src, target, SC_TARGET_MARKER, 10000, skill_lv, 0, 0, 0,
				skill_get_time(getSkillId(), skill_lv),
				SCSTART_NOAVOID | SCSTART_NOTICKDEF | SCSTART_NORATEDEF);
	} else {
		clif_skill_nodamage(src, *src, getSkillId(), skill_lv);
		map_foreachinallrange(skill_area_sub, src, skill_get_splash(getSkillId(), skill_lv), BL_CHAR,
			src, getSkillId(), skill_lv, tick, flag | BCT_ENEMY | 1, skill_castend_nodamage_id);
	}
}
