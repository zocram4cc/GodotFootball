// 0x1406749C0: may he be sent to this point, as the side's man with the ball stands.
#include <cmath>

#include "numbers.hpp"
#include "point_run.hpp"

namespace pes::point_run {
namespace {

bool FarEnoughAndNotBeyond(Match& match, const Vec3& point) {
  const Vec3 ball = match.Ball();
  const float x = ball.x - point.x, z = ball.z - point.z;
  if (!(kNumbers.point_from_ball_squared <= z * z + x * x)) return false;
  return !match.IsBeyond(0.0f);
}

}  // namespace

bool PointIsOn(Match& match, uint32_t man, const Vec3& point) {
  const uint32_t carrier = match.SidesManOnTheBall();
  if (carrier >= pes::touch::kPlayers) return false;
  const float facing = match.Facing(carrier);
  const Vec3 his = match.Position(man), ball = match.Ball();
  if (match.IsPast(ball.x, his.x, 0.0f) && kNumbers.near_across_m > std::fabs(his.z - ball.z))
    return FarEnoughAndNotBeyond(match, point);

  if (std::fabs(match.Turn(facing, match.BearingBetween(carrier, man))) > kNumbers.carrier_turned_deg) return false;
  const float to_point = match.BearingFromBall(point);
  const float x = his.x - ball.x, z = his.z - ball.z;
  const float away = std::sqrt(z * z + x * x);
  float near = 1.0f;  // 1 near the ball, 0 far from it
  if (kNumbers.look_near_m < away)
    near = away < kNumbers.look_far_m ? (away - kNumbers.look_far_m) / (kNumbers.look_near_m - kNumbers.look_far_m) : 0.0f;
  const float off = std::fabs(match.Turn(to_point, facing));
  if (off > near * kNumbers.look_extra_deg + kNumbers.look_narrow_deg) return false;
  if (off <= kNumbers.look_straight_deg) return FarEnoughAndNotBeyond(match, point);

  const float heading = match.Heading();
  const float going = match.Turn(heading, facing);
  if (std::fabs(going) <= kNumbers.carrier_upfield_deg) return FarEnoughAndNotBeyond(match, point);
  const float point_side = 0.0f <= match.Turn(heading, to_point) ? 1.0f : -1.0f;
  const float going_side = 0.0f > going ? -1.0f : 1.0f;
  if (point_side != going_side && std::fabs(his.z - ball.z) > kNumbers.other_side_across_m) return false;
  return FarEnoughAndNotBeyond(match, point);
}

}  // namespace pes::point_run
