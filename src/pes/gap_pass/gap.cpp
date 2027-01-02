// See gap.hpp.
#include "gap.hpp"

#include <cmath>

#include "numbers.hpp"

namespace pes::gap_pass {

bool InAGap(Match& match, const Scene& scene, const Vec3& place) {
  if (!match.MayFromBack()) return false;
  const float f = float(match.Forward());
  if (!(f * place.x <= scene.box_line + kPastBox_m)) return false;
  const Vec3 me = match.Position();
  const float dx = me.x - place.x, dz = me.z - place.z;
  if (!(dz * dz + dx * dx <= kNear2)) return false;
  if (std::fabs(match.HeadingOff(me, place)) > kPlaceAngle_deg) return false;
  const float across = std::fabs(place.z - scene.ball.z);
  if (kAcrossAtLeast_m > across || across > kAcrossAtMost_m) return false;
  if (!match.Past(match.Line(), scene.ball.x, kPastBall_m)) return false;
  if (kBallAngle_deg > std::fabs(match.HeadingOff(scene.ball, place))) return false;

  // The nearest of them across from him, on each side.
  float above = kNone, below = kNone, above_z = 0.0f, below_z = 0.0f;
  match.OrderThem();
  for (int k = 0; k < 11; ++k) {
    const uint32_t man = match.Opponent(k);
    if (man > 21) break;
    if (match.LeftOut(man)) continue;
    const Vec3 his = match.PositionOf(man);
    if (f * me.x > f * his.x) break;
    if (match.Occupied(man)) continue;
    const float off = his.z - me.z;
    const float gap = std::fabs(off);
    if (0.0f <= off) {
      if (above > gap) above = gap, above_z = his.z;
    } else if (below > gap) {
      below = gap, below_z = his.z;
    }
  }
  if (above >= kFound || below >= kFound) return false;
  if (kGapAtLeast_m > std::fabs(above_z - below_z)) return false;
  return !(place.z > above_z) && !(below_z > place.z);
}

}  // namespace pes::gap_pass
