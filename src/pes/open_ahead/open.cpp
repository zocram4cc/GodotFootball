// See open.hpp.
#include "open.hpp"

#include <cmath>

#include "numbers.hpp"

namespace pes::open_ahead {
namespace {

float Square(const Vec3& a, const Vec3& b) {
  const float dx = a.x - b.x, dz = a.z - b.z;
  return dz * dz + dx * dx;
}

}  // namespace

bool IsOpen(Match& match, const Vec3& ball, float half_width, uint32_t man) {
  const Vec3 me = match.Position(man);
  if (std::fabs(me.z) > half_width + kPastTouchline_m) return false;
  if (!match.ManPast(kOffLine_m)) return false;
  const Vec3 place = match.PlaceToBe();
  if (!(Square(place, ball) <= kBallWithin2)) return false;
  const uint32_t passer = match.Passer();
  if (passer > 21) return false;
  if (match.PasserPressed(passer) > kPasserFree) return false;
  float heading = 0.0f;
  if (!(place.z == ball.z && place.x == ball.x)) {
    float angle = match.Angle(place.x - ball.x, place.z - ball.z);
    if (0.0f > angle) angle += kTurn_rad;
    heading = angle * kDegrees;
  }
  if (match.SomeoneInView(passer, heading)) return false;

  const float mine = Square(me, place);
  for (int i = 0; i < kNearest; ++i) {
    const uint32_t opponent = match.NearOpponent(i);
    if (opponent > 21) continue;
    if (match.Apart(opponent) > kNearEnough) break;
    if (std::fabs(match.OffHeading(opponent)) > kBehindCone_deg) continue;
    if (Square(match.Position(opponent), place) <= mine) return false;
  }
  return true;
}

}  // namespace pes::open_ahead
