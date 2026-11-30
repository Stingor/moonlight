// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "resetefst.hpp"

#include "map/clif.hpp"
#include "map/map.hpp"
#include "map/status.hpp"

SkillNpcResetEfst::SkillNpcResetEfst() : SkillImpl(NPC_RESET_EFST) {
}

void SkillNpcResetEfst::castendNoDamageId(block_list *src, block_list *target, uint16 skill_lv, t_tick tick, int32& flag) const {
	clif_skill_nodamage(src, *target, getSkillId(), skill_lv);

	status_change* tsc = status_get_sc(target);

	if (tsc == nullptr || tsc->empty())
		return;

	// Groggy et Relieve sont NoClearance : ils restent.
	for (const auto &it : status_db) {
		const sc_type status = static_cast<sc_type>(it.first);

		if (tsc->getSCE(status) == nullptr || it.second->flag[SCF_NOCLEARANCE])
			continue;
		status_change_end(target, status);
	}
}
