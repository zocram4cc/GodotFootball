// Has PES give players the skills of a list.
#pragma once
#include "skills.hpp"

namespace pes::player_skills {

// From the next match on that PES loads: a man gets his skills when PES makes his row of the squad, and they go wherever PES copies it.
void HandOut(SkillList list);
// One man's own, beside what was handed out: bits of our skills, the player whose goal celebration he has (0 none), Star.
void Give(uint32_t player_number, uint64_t skills, uint32_t celebrated, bool star);
// The skills of ours the list in force gives the player of this number, as the number stands in PES's memory.
uint64_t SkillsOf(uint32_t player_number);
// The man whose goal celebration the list gives him, or 0.
uint32_t CelebrationOf(uint32_t player_number);
bool IsStar(uint32_t player_number);
// The list gives nobody anything.
bool NoneGiven();

}  // namespace pes::player_skills
