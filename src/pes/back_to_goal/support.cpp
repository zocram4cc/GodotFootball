// See support.hpp.
#include "support.hpp"

#include <cmath>

#include "numbers.hpp"

namespace pes::back_to_goal {

bool ServesTheMan(Match& match, const Pitch& pitch, uint32_t man) {
  const uint32_t carrier = match.Carrier();
  if (carrier > 21) return false;
  if (!match.HeldLongEnough()) return false;
  const int8_t forward = match.Forward();
  const Vec3 him = match.Position(carrier);
  if (kTurnedBack_deg > std::fabs(match.CarrierOffHeading())) return false;
  if (std::fabs(him.z) > pitch.inner_width) return false;
  const Vec3 me = match.Position(man);
  const float f = float(forward);
  const float up = me.x * f;
  if (pitch.box_line > up || up > pitch.far_line) return false;
  if (!(him.x * f <= up) && std::fabs(me.x - him.x) > kPastMe_m) return false;
  const float dx = me.x - him.x, dz = me.z - him.z;
  if (kNear2 > dz * dz + dx * dx) return true;
  if (kNarrow_m > std::fabs(dz)) return true;
  if (!(std::fabs(match.OffHeading(him, me)) > kSquare_deg)) return false;
  return !(kAcross_m <= std::fabs(me.z - him.z)) && !std::isnan(me.z - him.z);
}

}  // namespace pes::back_to_goal
