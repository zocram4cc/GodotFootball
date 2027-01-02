// 0x14068BD90: another runs that depth already.
#include <cmath>

#include "numbers.hpp"
#include "rules.hpp"

namespace pes::stop_first {

bool AnotherRunsThatDepth(Match& match) {
  const uint32_t man = match.Man();
  const int side = man >= kTeamSize && man < kPlayers;
  const int number = man < kPlayers ? int(man % kTeamSize) : 0;
  if (match.CoachsWord(number) != kNoWord) return false;
  const int wanted = match.CoachsZone();
  const int stands = match.ZoneOfHisPlace(), goes = match.ZoneOfHisAim();
  if (stands != wanted && goes != wanted) return false;
  const float place_z = match.PlannedPlace(man).z;
  if (match.StaysInsideTheBall() && std::fabs(place_z) > std::fabs(match.Ball().z)) return false;
  // PES asks the man's own word in every turn of the loop and skips the turn when he has none, which the check above requires: so it answers no
  // every time. Kept as PES has it (0x14068BF10).
  const int index = match.IndexInSide();
  bool somebody = false;
  for (int at = 0; at < int(kTeamSize) && !somebody; ++at) {
    if (match.CoachsWord(index) == kNoWord) continue;
    const uint32_t mate = uint32_t(side) * kTeamSize + uint32_t(at);
    if (!match.CanTakePart(mate)) continue;
    // Himself among them.
    somebody = kNumbers.same_depth_m > std::fabs(place_z - match.PlannedPlace(mate).z);
  }
  if (!somebody) return false;
  if (!match.CanTakePart(man) || !match.IsBeyond(kNumbers.beyond_margin_m)) return true;
  const Vec3 v = match.Velocity(man);
  const float speed = std::sqrt(v.y * v.y + v.x * v.x + v.z * v.z);
  return kNumbers.run_metres / (match.FramesPerSecond() * kNumbers.ticks_of_the_run) * kNumbers.run_share > speed;
}

}  // namespace pes::stop_first
