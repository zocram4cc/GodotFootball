// Where a man makes himself available to the man with the ball (0x14059F250): nine ways from him, each two degrees further off the way past the ball, and
// on each the places 4 to 15 m off. A place counts that is 6.5 m or more from the ball, has no opponent within 2.5 m, an open way from the ball and an
// open way for himself; of all, the one nearest to the point 0x140A62780 names for the other side wins.
#pragma once
#include <cmath>

#include "numbers.hpp"

namespace pes::offer_spot {

inline float Circle(float degrees) {
  if (degrees < 0) return degrees + 360.0f;
  if (degrees >= 360.0f) return degrees + -360.0f;
  return degrees;
}
inline bool NearTheTeamsHeading(float way, float team_heading) {
  float off = Circle(team_heading) - way;
  if (std::fabs(off) > 180.0f) off -= (off < 0 ? -1.0f : 1.0f) * 360.0f;
  return !(std::fabs(off) > kNumbers.most_off_team_heading);
}

}  // namespace pes::offer_spot
