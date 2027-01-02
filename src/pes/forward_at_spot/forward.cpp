// See forward.hpp.
#include "forward.hpp"

#include <cmath>

#include "numbers.hpp"

namespace pes::forward_at_spot {
namespace {

float Square(const Vec3& a, const Vec3& b) {
  const float dx = a.x - b.x, dz = a.z - b.z;
  return dz * dz + dx * dx;
}

}  // namespace

bool IsCovered(Match& match, int side, uint32_t man, const Vec3& place) {
  const int64_t named = int32_t(match.Named());
  const float mine = std::sqrt(Square(match.Position(man), place));
  const bool past = match.ManPast(kPast_m);
  const float slack = mine + kSlack_m;
  const int64_t kept = int32_t(match.Kept());
  for (int k = 0; k < 11; ++k) {
    const uint32_t mate = uint32_t(side * 11 + k);
    if (mate > 21 || !match.OnPitch(mate) || man == mate || int64_t(mate) == named || int64_t(mate) == kept) continue;
    if (match.Role(k) < kFirstForwardRole) continue;
    const Vec3 his = match.Position(mate);
    const Vec3 spot = match.Spot(k);
    if (Square(spot, his) > kByHisSpot2) continue;
    const float from_place = Square(his, place);
    if (from_place > slack * slack) continue;
    if (past && !(from_place <= mine * mine) && kIAmClose_m > mine) continue;
    if (kByHisSpot2 > Square(spot, place)) return true;
  }
  return false;
}

}  // namespace pes::forward_at_spot
