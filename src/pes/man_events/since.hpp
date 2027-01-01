// How many ticks ago did this man last do that (0x140A4E120)? The last four things of each man are kept, the newest first; PES does not look
// at the newest.
#pragma once
#include <cstdint>
#include <cstdlib>

#include "numbers.hpp"

namespace pes::man_events {

// World: TicksPerSecond(), LooksUpHisTeam(), Kind(k), Frame(k), Now().
template <typename World>
uint32_t TicksSince(World& he, uint32_t kind, const Numbers& n = {}) {
  const uint32_t never = uint32_t(int64_t(he.TicksPerSecond() * n.never_s + n.rounding));
  he.LooksUpHisTeam();
  for (int k = 1; k < n.kept; ++k) {
    if (he.Kind(k) != kind) continue;
    const int32_t ago = int32_t(he.Now() - he.Frame(k));
    const float ticks = float(ago);
    return uint32_t(int64_t(ticks < 0.0f ? -ticks : ticks));
  }
  return never;
}

}  // namespace pes::man_events
