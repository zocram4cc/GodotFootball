// 0x140694D10: he runs level with the man on the ball, off to his side, with nothing between.
#include <cmath>

#include "numbers.hpp"
#include "rules.hpp"

namespace pes::stop_second {

bool RunningBesideTheBall(Match& match) {
  uint32_t carrier = match.ManOnTheBall();
  if (carrier >= kPlayers) carrier = match.PassedTo();
  if (carrier >= kPlayers) return false;
  const uint32_t man = match.Man();
  const Vec3 him = match.Position(man), other = match.Position(carrier);
  if (std::abs(him.x - other.x) > kNumbers.beside_most_ahead_m) return false;
  const float heading = match.Heading();
  const float off = Apart(heading, match.BearingBetween(carrier, man));
  if (kNumbers.beside_least_deg > off || off > kNumbers.beside_most_deg) return false;
  const float towards_his_side = !(him.z > other.z) ? 180.0f : 0.0f;  // 180 also for no number, as PES
  if (match.OpponentInCone(carrier, towards_his_side, kNumbers.beside_cone_deg, kNumbers.beside_cone_m)) return false;
  if (kNumbers.beside_near_across_m > std::abs(match.Position(man).z - match.Position(carrier).z)) return true;
  return !match.IsBeyondOffsideLine(kNumbers.beside_offside_m);
}

}  // namespace pes::stop_second
