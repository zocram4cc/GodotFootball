#include "weight.hpp"

#include <cmath>

namespace pes::place_weight {

float Worth(Questions& q, const Numbers& n) {
  const float on = q.X() * q.Forward(), from = n.along_from_m - q.BoxLine(), to = n.along_to_m - q.BoxLine();
  float along = 0.0f;
  if (!(from >= on)) along = on >= to ? 1.0f : (on - from) / (to - from);  // not a number goes on to the slope, as in PES

  const float off = std::fabs(q.Z()), half = q.BoxHalfWidth();
  float wide = 0.0f;
  if (!(n.across_from_m >= off)) wide = off >= half ? 1.0f : (off - n.across_from_m) / (half - n.across_from_m);

  const float place = wide * q.WidthShare() + along;
  const float capped = 1.0f < place ? 1.0f : place;
  const float whole = q.BallPart() + capped;
  return 1.0f < whole ? 1.0f : whole;
}

}  // namespace pes::place_weight
