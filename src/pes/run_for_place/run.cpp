// See run.hpp.
#include "run.hpp"

#include <cmath>

#include "numbers.hpp"

namespace pes::run_for_place {

int WhoRunsFor(Match& match, const Scene& scene, uint32_t man, const Vec3& place) {
  const int side = int32_t(man) >= 11 && int32_t(man) < 22 ? 1 : 0;
  const uint32_t passer = match.Passer();
  if (passer > 21) return -1;
  if (std::fabs(place.z) > scene.half_width + kPastTouchline_m) return -1;
  // The place lies on the middle's side of the ball.
  const float of_place = 0.0f > place.z - scene.ball.z ? -1.0f : 1.0f;  // no number counts as +1, as PES
  const float of_middle = 0.0f > 0.0f - scene.ball.z ? -1.0f : 1.0f;
  if (of_place != of_middle) return -1;
  const int8_t forward = match.Forward();
  const float f = float(forward);
  if (kBallUpfield_m > f * scene.ball.x) return -1;
  if (!match.PasserFaces(passer, place, kFacing_deg)) return -1;

  const Vec3 me = match.Position(man);
  bool only_behind_me = false;
  if (!match.ManPast(man, kAlreadyPast_m)) only_behind_me = !match.Past(scene.ball.x, me.x, kBallPastMe_m);

  for (int k = 0; k < 11; ++k) {
    const uint32_t mate = uint32_t(side * 11 + k);
    if (mate > 21 || !match.OnPitch(mate) || man == mate || match.RunOf(k) != kTheRun) continue;
    const uint32_t ticks = match.RunTicks(k);
    if (ticks < uint32_t(int64_t(match.TicksPerSecond() * kRunAtLeast_s + kHalf))) continue;
    if (match.Record(mate) == kGivesUp) return -1;
    if (match.Excluded(mate)) continue;
    const int32_t since = int32_t(uint32_t(std::fabs(float(int32_t(match.SinceTouch(mate))))));
    if (since < int32_t(int64_t(match.TicksPerSecond() * kSettled_s + kHalf))) continue;
    if (match.Busy(mate)) continue;
    const Vec3 his = match.Position(mate);
    if (kAcrossApart_m > std::fabs(me.z - his.z)) continue;
    if (only_behind_me && f * his.x > f * me.x) continue;
    const float reach = match.Reach(mate);
    if (reach > kReachAtMost) continue;
    if (kReachNear > reach || match.ManPast(mate, kPast_m) || std::fabs(his.z) > kWide_m) return k;
    const float dx = his.x - scene.ball.x, dz = his.z - scene.ball.z;
    if (dz * dz + dx * dx > kBallNear2 || !match.Past(scene.ball.x, his.x, kPastBall_m)) return k;
    if (ticks > uint32_t(int64_t(match.TicksPerSecond() + kHalf))) return k;
    if (match.ViewFrom(mate, kCone_deg, kConeReach_m)) return k;
  }
  return -1;
}

}  // namespace pes::run_for_place
