// Which side a run is to go (PES 0x140695310): the caller's +1 or -1 is turned round when the man veers off his side's heading the
// other way while the man 0x1405969B0 names goes along it.
#pragma once

#include <cmath>

#include "numbers.hpp"

namespace pes::run_side_turn {

template <class Man>
void Turn(Man& he) {
  he.LookHimUp();
  const float speed = he.Speed();
  const float limit = kNumbers.limit_of / (he.TicksPerSecond() * kNumbers.limit_seconds) * kNumbers.limit_share;
  if (limit > speed) return;
  he.LookUpHisSide();
  const float off = he.OffTheHeading();
  if (kNumbers.veering > std::fabs(off)) return;
  const float veers = 0.f > off ? -1.f : 1.f;
  if (veers == he.Side()) return;
  if (!he.FindsTheMate()) return;
  if (!(std::fabs(he.MateOffTheHeading()) > kNumbers.mate_along)) he.SetSide(he.Side() * -1.f);
}

}  // namespace pes::run_side_turn
