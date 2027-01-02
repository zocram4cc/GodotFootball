// 0x1405A1CC0: the man on the ball, on the move, is going past a point of this man's way, and this man cannot be there soon enough after him.
#include <cmath>

#include "numbers.hpp"
#include "rules.hpp"

namespace pes::stop_second {

bool PassWouldBeCutOut(Match& match) {
  constexpr int kGoingFive = 5;  // what 0x140A58320 answers, OPEN
  const uint32_t passer = match.ManOnTheBall();
  if (passer >= kPlayers) return false;
  const uint32_t man = match.Man();
  if (man < kPlayers && match.SquaredDistance(passer, man) > kNumbers.cut_most_apart2_m2) return false;
  if (match.ThinkGoing(passer) == kGoingFive) return false;
  if (match.ThinkGoing(passer) == 0) return false;

  const Vec3& from = match.Position(passer);
  const float heading = Wrapped(match.BearingOfAim(passer));
  match.StepAhead(passer, heading, kNumbers.cut_ahead_m);
  const float speed = match.Speed(passer);
  if (match.PerTick(kNumbers.cut_least_speed_kmh) > speed) return false;  // no number goes on, as PES

  const float slow = match.PerTickOf(kNumbers.cut_reach_from_kmh);
  const float fast = match.PerTickOf(kNumbers.cut_reach_to_kmh) * kNumbers.cut_reach_to_share;
  float share = 0.0f;
  if (!(slow >= speed)) share = !(speed >= fast) ? (speed - slow) / (fast - slow) : 1.0f;
  const float reach = share * kNumbers.cut_reach_more_m + kNumbers.cut_reach_least_m;

  const uint8_t points = match.PathPoints(man);
  const uint8_t made_for = match.PathIndex(man);
  match.ThinkGoing(man);                           // PES asks these two and uses neither
  match.PerTickOf(kNumbers.cut_unused_kmh);
  for (uint8_t i = 1; i < points; ++i) {
    if (made_for > i) continue;
    const Vec3& to = match.PathPoint(man, i);
    const Vec3& back = match.PathPoint(man, uint8_t(i - 1));
    Vec3 meet;
    if (!match.PathMeets(back, to, from, meet)) continue;
    const Vec3& him = match.Position(man);
    float dx = him.x - to.x, dz = him.z - to.z;
    const float left2 = dz * dz + dx * dx;
    dx = back.x - to.x, dz = back.z - to.z;
    if (dz * dz + dx * dx > left2) {  // he is on this leg: the meeting point must not be behind him
      const float mx = meet.x - back.x, mz = meet.z - back.z, hx = him.x - back.x, hz = him.z - back.z;
      if (hz * hz + hx * hx > mz * mz + mx * mx) continue;
    }
    dx = from.x - meet.x, dz = from.z - meet.z;
    if (dz * dz + dx * dx > reach * reach) continue;
    const uint32_t his = match.FramesToMeeting(man);
    const uint32_t passers = match.FramesToMeeting(passer);
    const uint32_t spare = uint32_t(int64_t(match.FpsAsFloat() * kNumbers.cut_spare_s + 0.5f));
    if (int32_t(his) >= int32_t(spare + passers)) return true;
  }
  return false;
}

}  // namespace pes::stop_second
