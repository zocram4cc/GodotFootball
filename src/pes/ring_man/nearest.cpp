// 0x140A4EEF0.
#include "nearest.hpp"

#include <cmath>

#include "../angles.hpp"

namespace pes::ring_man {

uint32_t Nearest(Match& match, int32_t side, const Vec3& point, const float& bearing, float least_m, float most_m) {
  for (uint32_t number = 0; number < kTeamSize; ++number) {
    match.Enter(number, kNobody, kNoDistance);
    const uint32_t player = uint32_t(side) * kTeamSize + number;
    Vec3 at;
    if (player >= kPlayers || !match.Where(player, at)) continue;
    const float dx = at.x - point.x, dz = at.z - point.z;
    const float distance2 = dz * dz + dx * dx;
    if (distance2 >= most_m * most_m || least_m * least_m >= distance2) continue;
    const float off = Signed(match.BearingTo(point, player) - bearing);
    const float half = match.HalfWidth();
    if (std::abs(off) > half) continue;
    match.Enter(number, player, distance2);
  }
  return match.FirstSorted();
}

}  // namespace pes::ring_man
