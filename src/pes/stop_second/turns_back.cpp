// 0x14068E300: the man on the ball goes, kicks and looks back across, away from the side this man is on, and does not face his place.
#include "numbers.hpp"
#include "rules.hpp"

namespace pes::stop_second {

bool ManOnTheBallTurnsBack(Match& match) {
  constexpr int kThinkFive = 5;             // OPEN: which think state this is
  constexpr float kTurn = 6.2831855f, kDegrees = 57.295776f;
  const uint32_t man = match.Man();
  if (match.ThinkState(man) == kThinkFive) return false;
  const uint32_t carrier = match.ManOnTheBall();
  if (carrier >= kPlayers) return false;
  if (!match.IsBeyondOffsideLine(kNumbers.back_offside_m)) return false;
  const int age = match.RunAge();
  if (uint32_t(age) < uint32_t(int64_t(match.FpsAsFloat() * kNumbers.back_age_s + 0.5f))) return false;
  const float away = match.Position(man).z <= match.Position(carrier).z ? 0.0f : 180.0f;
  const float course = match.Course(carrier);
  const float kick = match.KickBearing(carrier);
  const float body = match.Facing(carrier);
  if (AngleBetween(away, course) > kNumbers.back_turned_deg) return false;
  if (AngleBetween(away, kick) > kNumbers.back_turned_deg) return false;
  if (AngleBetween(away, body) > kNumbers.back_turned_deg) return false;
  const Vec3 place = match.AdjustedPlace();
  const Vec3 other = match.Position(carrier), him = match.Position(man);
  float dx = other.x - place.x, dz = other.z - place.z;
  if (kNumbers.back_least_place_m2 > dz * dz + dx * dx) return false;
  dx = other.x - him.x, dz = other.z - him.z;
  if (kNumbers.back_least_apart_m2 > dz * dz + dx * dx) return false;
  float to_place = 0.0f;
  if (place.z != other.z || place.x != other.x) {
    to_place = match.Atan2(place.x - other.x, place.z - other.z);
    if (0.0f > to_place) to_place += kTurn;
    to_place *= kDegrees;
  }
  return !(kNumbers.back_not_facing_deg > AngleBetween(body, to_place));
}

}  // namespace pes::stop_second
