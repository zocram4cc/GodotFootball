// See run.hpp.
#include "run.hpp"

#include <cmath>

#include "numbers.hpp"

namespace pes::run_beside {
namespace {

// Where he has to stand: far upfield already, or past a line, and not yet past the man-own mark.
bool InPosition(Match& m, const Scene& scene, const Vec3& me) {
  if (!m.ManPast(kOffside_m) && !m.Past(scene.their_line, me.x, kOffside_m) && !m.Past(scene.own_line, me.x, kOwnLine_m)) return false;
  return !m.ManPast(kAlreadyThere_m);
}

}  // namespace

bool RunBeside(Match& match, const Scene& scene, uint32_t man, Vec3& place) {
  const Vec3 me = match.Position(man);
  if (!(float(scene.forward) * me.x <= scene.box_line - kShortOfBox_m)) return false;
  const uint32_t mate = match.Mate();
  const Vec3 his = match.Position(mate);
  if (std::fabs(me.z - his.z) > kAcross_m) return false;
  if (std::fabs(me.x - his.x) > kAlong_m) return false;
  if (!match.Past(me.x, his.x, kPastMate_m)) return false;
  if (!InPosition(match, scene, me)) return false;

  const float apart = std::fabs(his.z - me.z);
  float wide = kWideOfMate_m;
  if (!(kApartAtLeast_m <= apart + wide)) wide = ((kApartAtLeast_m - apart) - wide) + wide;
  place = Vec3{scene.their_line, 0.0f, 0.0f};
  place.z = (0.0f <= his.z - me.z ? 1.0f : -1.0f) * wide + his.z;
  const float from_ball = place.z - scene.ball_z;
  if (!(std::fabs(from_ball) <= kFromBall_m)) place.z = (0.0f > from_ball ? -1.0f : 1.0f) * kFromBall_m + scene.ball_z;

  // One man about the place is allowed if the mate has it in view.
  uint8_t allowed = match.InCone(mate, place, 0.0f, kPlaceCone_deg, kPlaceRadius_m) ? 1 : 0;
  if (match.AroundPlace(place, kPlaceRadius_m) > allowed) return false;

  float heading = 0.0f;
  if (!(place.z == me.z && place.x == me.x)) {
    float angle = match.Angle(place.x - me.x, place.z - me.z);
    if (0.0f > angle) angle += kTurn_rad;
    heading = angle * kDegrees;
  }
  const float dx = me.x - place.x, dz = me.z - place.z;
  const float reach = std::sqrt(dz * dz + dx * dx) + kPastPlace_m;
  allowed = match.InCone(mate, me, heading, kWayCone_deg, reach) ? 1 : 0;
  if (!(match.InTheWay(me, heading, kWayCone_deg, reach) <= allowed)) return false;
  return match.Order(place);
}

}  // namespace pes::run_beside
