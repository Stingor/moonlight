// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "seedtrap.hpp"

#include "map/skill.hpp"

SkillNpcSeedTrap::SkillNpcSeedTrap() : SkillImpl(NPC_SEEDTRAP) {
}

void SkillNpcSeedTrap::castendPos2(block_list* src, int32 x, int32 y, uint16 skill_lv, t_tick tick, int32& flag) const {
	skill_unitsetting(src, getSkillId(), skill_lv, x, y, flag);
}
