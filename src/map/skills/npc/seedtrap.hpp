// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#pragma once

#include "../skill_impl.hpp"

// Jardin du Temps (Lake of Fire, Hall of Life), d'apres patnawa/rathena_pn [Stingor]
class SkillNpcSeedTrap : public SkillImpl {
public:
	SkillNpcSeedTrap();

	void castendPos2(block_list* src, int32 x, int32 y, uint16 skill_lv, t_tick tick, int32& flag) const override;
};
