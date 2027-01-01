// See outlet.hpp. With nobody in the list who qualifies, every midfielder is the one: PES's own.
#include "outlet.hpp"

#include <cmath>

#include "numbers.hpp"

namespace pes::nearest_outlet {

bool IsTheOne(Match& match, uint32_t man, const Vec3& carrier) {
  for (int i = 0; i < 11; ++i) {
    const uint32_t mate = match.Listed(i);
    if (mate > 21) return false;
    if (!OfTheRoles(match.Role(mate))) continue;
    if (match.MeasureOf(mate) > kWithin2) continue;
    if (std::fabs(match.OffHeading(mate)) > kAngle_deg) continue;
    const Vec3 his = match.Position(mate);
    if (std::fabs(his.x - carrier.x) > kAlong_m) continue;
    if (kAcross_m <= std::fabs(his.z - carrier.z) || std::isnan(his.z - carrier.z)) return mate == man;
  }
  return true;
}

}  // namespace pes::nearest_outlet
