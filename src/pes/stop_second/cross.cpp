// 0x1405A4B90: a side's cross is on its way (the ball has just been struck from far enough out, towards the goal), or the man crossing is about
// to hit it: he shapes to kick from the side of the box with the ball at his feet and the goal less than 50 degrees off the line to him.
#include <cmath>

#include "numbers.hpp"
#include "rules.hpp"

namespace pes::stop_second {
namespace {

// Wide enough of the line from the ball's start to where it is for the goal to lie that way.
bool LeadsToGoal(Match& match, const Vec3& from, const Vec3& to, uint8_t forward) {
  const float goal = match.GoalBearing(forward);
  return !(std::abs(Signed(Wrapped(match.BearingInTurn(from, to)) - goal)) > kNumbers.cross_goal_deg);
}

}  // namespace

bool CrossOnItsWay(Match& match, int side) {
  constexpr int32_t kOnePass = 1;        // the event's kind
  constexpr int kTheKick = 9;            // the motion of his body
  constexpr int kPlaceWanted = 3;        // what 0x140A510F0 answers of where he stands, OPEN
  uint32_t carrier = match.ManOnTheBall();
  if (carrier >= kPlayers) carrier = match.PassedTo();
  if (carrier >= kPlayers) {
    match.ForwardByteOf(side);
    carrier = match.ManForTheBall(side);
    if (carrier >= kPlayers) return false;
  }
  const uint8_t forward = match.ForwardByteOf(side);
  const int other = uint32_t(side) <= 1 ? side == 0 : 0;
  const uint32_t state = match.AttackState(other);  // 3 and 4: OPEN, taken here as the ball already struck

  if (state - 3 <= 1) {
    const Vec3 ball = match.Ball();
    if (std::abs(ball.z) > match.BoxLine() - kNumbers.cross_inside_box_line_m) return false;
    if (0.0f > float(int8_t(forward)) * ball.x) return false;
    const int back = match.LastEventsPlayer() == carrier ? 1 : 0;  // his own touch after it: take the one before
    const Played played = match.EventAgo(back);
    if (played.kind != kOnePass) return false;
    const int32_t ago = int32_t(match.Tick() - played.tick);
    const int32_t age = int32_t(std::abs(float(ago)));
    if (age > match.Fps() * kNumbers.cross_age_s) return false;
    const Vec3& start = match.PlaceOf(played);
    const Vec3 now = match.Ball();
    const float dx = now.x - start.x, dz = now.z - start.z;
    if (kNumbers.cross_least_flown2_m2 > dz * dz + dx * dx) return false;
    return LeadsToGoal(match, start, match.BallRecord(), forward);
  }

  if (match.MotionAction(carrier) != kTheKick) return false;
  const uint32_t his = match.ManNamedBy(carrier);
  if (his >= kPlayers) return false;
  const Vec3& at = match.Position(his);
  if (match.PlaceAnswer(side, at, state) != kPlaceWanted) return false;
  if (std::abs(at.z) > match.BoxLine() - kNumbers.cross_inside_box_line_m) return false;
  if (0.0f > float(int8_t(forward)) * at.x) return false;
  const Vec3& ball = match.BallNow();
  const float dx = ball.x - at.x, dz = ball.z - at.z;
  if (kNumbers.cross_least_flown2_m2 > dz * dz + dx * dx) return false;
  return LeadsToGoal(match, ball, at, forward);
}

}  // namespace pes::stop_second
