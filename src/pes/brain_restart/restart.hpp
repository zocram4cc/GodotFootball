// Is it this brain's side's turn at the stoppage (0x140926E40)? In state 7 of +0x11B0 the other side acts, else the side named at +0x1558; the
// one whose turn it is gets its four steps. No numbers but that state.
#pragma once
#include <cstdint>

namespace pes::brain_restart {

// World: State(), NamedSide(), Side(), Acts().
template <typename World>
void ActAtTheStoppage(World& he) {
  constexpr uint8_t kOtherSidesState = 7;  // OPEN: its name
  const bool named = he.NamedSide() == he.Side();
  if (he.State() != kOtherSidesState ? named : !named) he.Acts();
}

}  // namespace pes::brain_restart
