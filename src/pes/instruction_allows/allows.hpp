// Do his instructions send him (0x140607BC0)? Not while 0x140A63950 says so. Instruction 6 with its part 1; instruction 3 with part 0 or 1 when
// a mate it pairs him with stands on the ball's side of the pitch; instruction 7 with part 0 or 1.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::instruction_allows {

// World: AsksAboutTen(n), LooksUpHisSide(), Has(instruction), Part(k), IsInPlay(man), Pairs(mate, instruction), AimZ(), MateZ(mate),
// FirstOfHisSide(), Me().
template <typename World>
bool IsSent(World& he, const Numbers& n = {}) {
  if (he.AsksAboutTen(n.asked_ten)) return false;
  he.LooksUpHisSide();
  if (he.Has(n.always) && he.Part(1)) return true;
  if (he.Has(n.with_a_mate) && (he.Part(0) || he.Part(1))) {
    for (int i = 0; i < n.men; ++i) {
      const int mate = he.FirstOfHisSide() + i;
      if (mate == he.Me() || static_cast<unsigned>(mate) > 21 || !he.IsInPlay(mate)) continue;
      if (!he.Pairs(mate, n.with_a_mate)) continue;
      const bool aim_side = !(0.0f > he.AimZ());  // !(>): PES's side for a number that is not one
      if (aim_side == !(0.0f > he.MateZ(mate))) return true;
    }
  }
  return he.Has(n.on_his_own) && (he.Part(0) || he.Part(1));
}

}  // namespace pes::instruction_allows
