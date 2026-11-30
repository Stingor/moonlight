// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#pragma once

#include "../skill_impl.hpp"

// Jardin du Temps (Lake of Fire, Hall of Life), d'apres patnawa/rathena_pn [Stingor]
class SkillNpcTargetMarker : public SkillImpl {
public:
	SkillNpcTargetMarker();

	void castendNoDamageId(block_list *src, block_list *target, uint16 skill_lv, t_tick tick, int32& flag) const override;
};
