#include "hands.hpp"

#include <cmath>

namespace pes::keeper_hands {
namespace {

// Not a number stays one: PES's jumps let it through to the division.
float Share(float value, float full) { return 0.0f >= value ? 0.0f : value >= full ? 1.0f : value / full; }
float InTurn(float a) {
  if (0.0f > a) return a + 360.0f;
  return a < 360.0f ? a : a - 360.0f;
}
float Wrapped(float d) {
  if (std::fabs(d) > 180.0f) d -= (0.0f > d ? -1.0f : 1.0f) * 360.0f;
  return d;
}

// A straight ball within his reach that he faces squarely may be caught harder.
float CatchBonus(Match& m, int frame, float distance, float course, float bearing, float facing, const Vec3& ball, const Numbers& n) {
  if (!(n.straight > std::fabs(m.Turn(course, bearing)))) return 1.0f;
  if (!(m.ReachAbility() * 0.01f * n.reach_share > ball.y)) return 1.0f;
  const float off = std::fabs(m.Turn(InTurn(m.BearingOfTheAnalysis() + 180.0f), facing));
  if (distance > n.long_way && n.long_turned > off) return n.long_bonus;
  return n.turned > off ? n.bonus : 1.0f;
}

// Running across, away from the side the ball is on.
bool IsRunningAway(Match& m, const Vec3& ball, float facing, const Numbers& n) {
  if (!(m.KmhNow() > n.moving) || m.MotionForbids()) return false;
  const float course = m.Course(), to_ball = m.BearingToTheBall(ball);
  const float his = Wrapped(InTurn(course) - InTurn(facing)), its = Wrapped(InTurn(to_ball) - InTurn(facing));
  if (!(0.0f > its * his)) return false;
  const float across = std::fabs(his);
  if (!(across > n.across_from) || !(n.across_to > across)) return false;
  return std::fabs(m.Turn(course, to_ball)) > n.away;
}

}  // namespace

Hands Choose(Match& m, int side, int frame, int& wait, const Numbers& n) {
  wait = 0;
  frame = frame < 0 ? 0 : frame > n.last_frame ? n.last_frame : frame;
  const float kmh = m.BallKmh(frame);
  const float catching = Share(m.CatchingAbility(), 99.0f);
  const Vec3 spot = m.SpotOfTheEvent(), him = m.Place();
  const float dx = him.x - spot.x, dz = him.z - spot.z, distance = std::sqrt(dz * dz + dx * dx);
  m.AskSetting();
  const float ability = catching * 100.0f;
  const int since = m.SinceEvent();
  float limit = Share(distance, n.far) * 100.0f * n.far_gain / 100.0f + n.far_base;
  limit = (limit - n.catch_base) * ability / 100.0f + n.catch_base;

  const float course = m.BallCourse(frame), bearing = m.BearingOfTheAnalysis(), facing = m.Facing();
  const Vec3 ball = m.BallAt(frame);
  const float bonus = CatchBonus(m, frame, distance, course, bearing, facing, ball, n);
  const bool running_away = IsRunningAway(m, ball, facing, n);
  const float fps = m.Fps(), soon = m.Fps() * n.latest;
  const float ready = (fps * n.soonest - soon) * ability / 100.0f + soon;
  if (running_away) return Hands::kNeither;

  const float held = m.Setting() * n.setting_share_num / n.setting_share_den;
  const int first = int(int64_t(m.Fps() * held + 0.5f));
  if (since < first && side != m.EventSide()) {
    wait = int(int64_t(m.Fps() * held + 0.5f)) - since;
    return Hands::kNeither;
  }
  if (since < int(ready) && side != m.EventSide()) {
    wait = int(ready) - since;
    return Hands::kNeither;
  }
  if (bonus * limit > kmh) return Hands::kCatch;
  return ability * n.punch_gain / 100.0f + n.punch_base > kmh ? Hands::kPunch : Hands::kNeither;
}

}  // namespace pes::keeper_hands
