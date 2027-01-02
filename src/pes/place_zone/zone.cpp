// See zone.hpp. Each line starts from the shift the one before it left, unless `was` says otherwise: PES's own.
#include "zone.hpp"

#include <cmath>

#include "numbers.hpp"

namespace pes::place_zone {

Zone ZoneOf(Match& match, const Lines& lines, int8_t forward, float x, float z, int32_t was) {
  const float f = float(forward);
  const float middle = (lines.their_front - lines.their_back) * kHalfWay / kWhole + lines.their_back;
  float shift = 0.0f;
  if (was == 0) shift = -kStick_m;
  else if (uint32_t(was - 1) <= 1) shift = kStick_m;
  if (!(x * f <= (f * shift + middle) * f)) return kPastTheirMiddle;

  if (was == 4) shift = kStick_m;
  else if (uint32_t(was - 2) <= 1) shift = -kStick_m;
  if (!(x * f > (f * shift + lines.our_back) * f)) return kBehindOurLine;

  if (was == 2) shift = -kStick_m;
  else if ((uint32_t(was - 1) & ~2u) == 0) shift = kStick_m;
  if (!(std::fabs(z) <= lines.inner_width + shift)) return kWide;

  const float dividing = match.DividingLine();
  if (was == 1) shift = -kStick_m;
  else if (was == 3) shift = kStick_m;
  return f * x > (f * shift + dividing) * f ? kAhead : kShort;
}

}  // namespace pes::place_zone
