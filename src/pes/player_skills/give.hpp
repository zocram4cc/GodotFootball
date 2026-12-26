// Has PES give players the skills of a list.
#pragma once
#include "skills.hpp"

namespace pes::player_skills {

// From the next match on that PES loads: a man gets his skills when PES makes his row of the squad, and they go wherever PES copies it.
void HandOut(SkillList list);
// The skills of ours the list in force gives the player of this number, as the number stands in PES's memory.
uint64_t SkillsOf(uint32_t player_number);
bool NoneGiven();

}  // namespace pes::player_skills
