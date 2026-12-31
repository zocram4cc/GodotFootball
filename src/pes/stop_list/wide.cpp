// Where the man stands across the pitch against the ball: too far from it, on the wrong side of it, or out beyond his own place.
#include <cmath>

#include "rules.hpp"

namespace pes::stop_list {
namespace {

float SignOf(float side) { return 0.0f > side ? -1.0f : 1.0f; }

}  // namespace

// No unless the ball is within the goal area's width and past the box line, and he is as wide as the box or wider. Then over when he is at least
// 17 m across from the ball, less up to 7 m the nearer he is to their goal line (from nothing at the box line to all 7 m at the penalty mark).
bool WideOfABallInTheMiddle(Match& match) {
  constexpr float kAcross_m = 17.0f, kLess_m = 7.0f;
  const Vec3 ball = match.Ball();
  const Pitch pitch = match.ThePitch();
  if (std::fabs(ball.z) > pitch.goal_area_half_width) return false;
  if (pitch.box_line > match.Forward() * ball.x) return false;
  const Vec3 at = match.Position(match.Man());
  if (pitch.box_half_width > std::fabs(at.z)) return false;
  const float along = std::fabs(at.x);
  float share = 0.0f;
  if (pitch.box_line < along) share = along < pitch.penalty_mark ? (along - pitch.box_line) / (pitch.penalty_mark - pitch.box_line) : 1.0f;
  return kAcross_m - share * kLess_m <= std::fabs(ball.z - at.z);
}

// No unless the ball is past the penalty mark and he is past the box line. Over at once when he is on the ball's side of the pitch, inside the ball
// yet wider than the goal area, less than 14 m across from the ball, and he or the ball is less than 3 m short of the goal area's line, or beyond it.
// Else no when: he is short of the penalty mark, 8 m or more behind the ball, and his motion takes him within the goal area's width, less than 22 m
// across from the ball; or he is inside the box's width and less than 20 m across from the ball; or less than 10 m across from it. Else over when he
// is on the ball's side.
bool WrongSideForTheCross(Match& match) {
  constexpr float kBeside_m = 14.0f, kShortOfTheLine_m = -3.0f, kShortOfTheBall_m = -8.0f, kAimAcross_m = 22.0f, kInTheBox_m = 20.0f, kClose_m = 10.0f;
  const Pitch pitch = match.ThePitch();
  const Vec3 ball = match.Ball();
  const float forward = match.Forward();
  if (pitch.penalty_mark > forward * ball.x) return false;
  const uint32_t man = match.Man();
  const Vec3 at = match.Position(man);
  if (pitch.box_line > at.x * forward) return false;
  if (SignOf(at.z) == SignOf(ball.z) && std::fabs(ball.z) > std::fabs(at.z) && std::fabs(at.z) > pitch.goal_area_half_width &&
      kBeside_m > std::fabs(at.z - ball.z)) {
    const float line = forward * pitch.goal_area_line;
    if (IsFarther(forward, line, at.x, kShortOfTheLine_m) || IsFarther(forward, line, ball.x, kShortOfTheLine_m)) return true;
  }
  if (pitch.penalty_mark > at.x * forward && !IsFarther(forward, ball.x, at.x, kShortOfTheBall_m)) {
    const Vec3 aim = match.Aim(man);
    if (pitch.goal_area_half_width > std::fabs(aim.z) && kAimAcross_m > std::fabs(aim.z - ball.z)) return false;
  }
  if (pitch.box_half_width > std::fabs(at.z) && kInTheBox_m > std::fabs(at.z - ball.z)) return false;
  if (kClose_m > std::fabs(ball.z - at.z)) return false;
  return SignOf(at.z) == SignOf(ball.z);
}

// No unless the ball is past the penalty mark and no nearer the middle than 1 m inside the goal area's width, and he is on the ball's side of the
// pitch and no wider than the box. Over when the place found for him is on that side too, neither the ball nor he is wider than it, and it is 3 m or
// more outside the goal area's width.
bool PlaceWiderThanTheBall(Match& match) {
  constexpr float kInsideTheGoalArea_m = 1.0f, kOutsideTheGoalArea_m = 3.0f;
  const Vec3 ball = match.Ball();
  const Pitch pitch = match.ThePitch();
  if (pitch.penalty_mark > match.Forward() * ball.x) return false;
  if (pitch.goal_area_half_width - kInsideTheGoalArea_m > std::fabs(ball.z)) return false;
  const Vec3 at = match.Position(match.Man());
  if (SignOf(at.z) != SignOf(ball.z) || std::fabs(at.z) > pitch.box_half_width) return false;
  match.FindPlace();
  const Vec3 place = match.Place();
  if (SignOf(ball.z) != SignOf(place.z)) return false;
  if (std::fabs(ball.z) > std::fabs(place.z) || std::fabs(at.z) > std::fabs(place.z)) return false;
  return pitch.goal_area_half_width + kOutsideTheGoalArea_m <= std::fabs(place.z);
}

}  // namespace pes::stop_list
