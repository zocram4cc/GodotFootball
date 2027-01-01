// Which of the two columns of his settings does he weigh with (0x140612660)? The bold one while his team is in state 2, or he has instruction
// 29, or the team's switch at +0xB6E0 is on and the ball is aimed into their half; else the careful one.
#pragma once

#include "numbers.hpp"

namespace pes::run_settings {

// World: TeamState(), HasInstruction(n), TeamSwitch(), AimForward().
template <typename World>
bool IsBold(World& he, const Numbers& n = {}) {
  if (he.TeamState() == n.team_state) return true;
  if (he.HasInstruction(n.instruction)) return true;
  if (!he.TeamSwitch()) return false;
  return !(0.0f > he.AimForward());
}

}  // namespace pes::run_settings
