// For adapters of rules a skill of ours counts in: whether a man who plays has it.
#pragma once
#include "../runner_memory.hpp"
#include "skills.hpp"

void pes_fn_140A489F0(PesState& s);

namespace pes::player_skills {

// player: 0 to 21. The registers are as after any call.
inline bool HasOnThePitch(PesState& s, uint32_t player, Skill skill) {
  constexpr uint64_t kAbilities = 0x70, kSkills = 0x40;
  if (!carrier::IsPlayer(player)) return false;
  const uint64_t condition = Call<uint64_t>(s, pes_fn_140A489F0, carrier::Main(), player);
  return condition && Has(At<uint64_t>(condition + kAbilities + kSkills), skill);
}

}  // namespace pes::player_skills
