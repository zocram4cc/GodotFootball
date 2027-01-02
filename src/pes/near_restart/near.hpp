// Is he in on the restart (0x14052F370)? Only at restart kind 4: yes if the man in his place on the other side has just done thing 45,
// or if he stands within 30 m of the restart's spot.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::near_restart {

// World: Play(), Restart(), TheirNewestKind(place), HisX/Z(), SpotX/Z().
template <typename World>
bool IsInOnIt(World& he, int man, const Numbers& n = {}) {
  if (he.Play() != n.play_state || he.Restart() != n.restart_kind) return false;
  const int place = static_cast<unsigned>(man) <= 21 ? man % 11 : 0;
  // PES looks the other team up whether it reads it or not.
  const uint32_t newest = he.TheirNewestKind(place);
  if (place < 11 && newest == n.kind_that_counts) return true;
  he.LooksAtHim(man);
  const float x = he.SpotX() - he.HisX(), z = he.SpotZ() - he.HisZ();
  return n.within_m2 > z * z + x * x;
}

}  // namespace pes::near_restart
