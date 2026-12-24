// Every number is PES's (0x14050D280, 0x14050E770), in metres.
#include "restart.hpp"

#include <cmath>

namespace pes::restart {
namespace {

constexpr float kThrowInOutside = 0.25f, kThrowInFromCorner = 1.0f;
constexpr float kGoalKickInside = 0.7f, kGoalKickBesideGoal = 2.6f;  // from the goal area's line towards the goal line; from the middle
constexpr float kCornerFromEnd = 0.3f, kCornerFromSide = 0.8f;       // without a taker
constexpr float kFreeKickFromSide = 2.0f;
constexpr float kRightFooted = 200, kOtherFoot = 240;  // degrees

float Sign(float v) { return v < 0 ? -1.0f : 1.0f; }
float Within(float v, float most) { return std::abs(v) > most ? most * Sign(v) : v; }

Spot GoalKick(const Field& field, const Spot& from) {
  return {(field.goal_area_line + kGoalKickInside) * Sign(from.x), 0, kGoalKickBesideGoal * Sign(from.z)};
}

// Neither a wall of the pitch's edge nor the corner may be in the taker's way.
Spot Reachable(Restart restart, const Field& field, Spot spot) {
  if (restart == Restart::kFreeKick) spot.z = Within(spot.z, field.half_width - kFreeKickFromSide);
  return spot;
}

}  // namespace

Restart OverTheGoalLine(float ball_x, float last_side_attacks) { return last_side_attacks * ball_x < 0 ? Restart::kCorner : Restart::kGoalKick; }

float CornerAngle(const Spot& ball, bool left_footed) { return (left_footed ? 1 : -1) * Sign(ball.x) * Sign(ball.z) > 0 ? kRightFooted : kOtherFoot; }

Spot WhereTheBallWentOut(Restart restart, const Field& field, const Spot& ball, const Corner& corner) {
  switch (restart) {
    case Restart::kKickOff: case Restart(7): return {};  // 7: a period is over
    case Restart::kThrowIn: return {Within(ball.x, field.half_length - kThrowInFromCorner), 0, (field.half_width + kThrowInOutside) * Sign(ball.z)};
    case Restart::kGoalKick: return GoalKick(field, ball);
    case Restart::kCorner: {
      const float x = corner.has_taker ? corner.step_x + field.half_length : field.half_length - kCornerFromEnd;
      const float z = corner.has_taker ? corner.step_z + field.half_width : field.half_width - kCornerFromSide;
      return {x * Sign(ball.x), 0, z * Sign(ball.z)};
    }
    case Restart::kPenalty: return {field.penalty_mark * Sign(ball.x), 0, 0};
    default: return Reachable(restart, field, ball);
  }
}

Spot WhereTheFoulWas(Restart restart, const Field& field, const Spot& foul, float side_attacks) {
  const bool in_own_goal_area = std::abs(foul.z) < field.goal_area_half_width && side_attacks * foul.x < -field.goal_area_line;
  Spot spot = in_own_goal_area ? GoalKick(field, foul) : foul;
  spot.x = Within(spot.x, field.half_length), spot.z = Within(spot.z, field.half_width);
  return Reachable(restart, field, spot);
}

}  // namespace pes::restart
