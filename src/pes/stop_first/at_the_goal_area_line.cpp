// 0x14068F600: he has come to the goal area line, and running on brings him nothing.
#include <cmath>

#include "numbers.hpp"
#include "rules.hpp"

namespace pes::stop_first {
namespace {

// The way from the ball to his planned place, degrees.
float WayFromTheBall(Match& match, const Vec3& place, const Vec3& ball) {
  if (place.z == ball.z && place.x == ball.x) return 0;
  float way = match.Atan2(place.x - ball.x, place.z - ball.z);
  if (0.0f > way) way += 6.2831854820251465f;
  return way * 57.2957763671875f;
}

// Whether an opponent ahead of him, not farther across from the ball, stands between his course and the ball.
bool AnOpponentBetween(Match& match, const Vec3& his, const Vec3& ball, float heading) {
  const float forward = match.Forward();
  const float to_ball = std::fabs(match.Turn(heading, match.BearingToBall(match.Man())));
  for (int at = 0; at < int(kTeamSize); ++at) {
    const uint32_t other = match.OpponentByDepth(at);
    if (other >= kPlayers) continue;
    const Vec3 it = match.Position(other);
    if (forward * his.x > forward * it.x) return false;
    if (std::fabs(it.z - ball.z) > std::fabs(his.z - ball.z)) continue;
    if (match.OpponentInTheFan(other, heading, to_ball + to_ball, kNumbers.fan_reach_m)) return true;
  }
  return false;
}

}  // namespace

bool AtTheGoalAreaLine(Match& match) {
  const uint32_t man = match.Man();
  const Vec3 his = match.Position(man);
  const float line = match.GoalAreaLine(), forward = match.Forward();
  if (forward * his.x > line + kNumbers.past_goal_area_m) return true;
  if (match.OrderKind() == kNumbers.order_to_the_line) return line - kNumbers.short_of_line_ordered_m <= forward * his.x;
  if (line - kNumbers.short_of_line_m > his.x * forward) return false;
  const Vec3 ball = match.Ball();
  if (!match.IsPast(ball.x, his.x, kNumbers.ball_ahead_m)) return false;
  const float heading = match.Heading();
  const Vec3 place = match.PlannedPlace(man);
  if (kNumbers.faces_from_ball_deg > std::fabs(match.Turn(heading, WayFromTheBall(match, place, ball)))) return true;
  if (match.OpponentInTheCone(heading, kNumbers.cone_deg, kNumbers.cone_reach_m)) return true;
  if (match.IsPast(ball.x, his.x, kNumbers.ball_barely_behind_m)) return true;
  return AnOpponentBetween(match, his, ball, heading);
}

}  // namespace pes::stop_first
