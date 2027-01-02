// The order of the sums is PES's (0x142121920, 0x14211FE20, 0x142120E60, 0x14211F090): another one rounds differently.
#include "shot.hpp"

namespace pes::carrier_shot {

float Square(float x) { return x * x; }

float Rise(float x, float from, float to) {
  if (x <= from) return 0;
  return x >= to ? 1 : (x - from) / (to - from);  // as here and in WorthOfPlace, a NaN stays one
}

float TurnAllowedClose(float allowed, float distance, float edge, float less_when_far, float far_from) {
  return allowed - Rise(distance, edge - far_from, edge) * less_when_far;
}

float TurnAllowedAsPlanned(float distance, const Band& band, bool good_weak_foot, const Numbers& numbers) {
  const auto& n = numbers.planned;
  const float near = distance <= band.near ? 1 : distance >= band.far ? 0 : (distance - band.far) / (band.near - band.far);
  return good_weak_foot ? near * n.turned_more_two_footed + n.turned_two_footed : near * n.turned_more_when_near + n.turned;
}

bool IsGoodEnough(const HardShot& shot, const Numbers& numbers) {
  const auto& n = numbers.from_the_side;
  const float finishing = shot.has_shooting_skill ? shot.finishing + n.for_a_shooting_skill : shot.finishing;
  const float hard = Rise(shot.angle, shot.angles.near, shot.angles.far) * n.by_angle + Rise(shot.distance, shot.distances.near, shot.distances.far) * n.by_distance +
                     Rise(shot.turned, n.turn_from, n.turn_from + n.turn_over) * n.by_turn;
  return !(Rise(finishing, n.finishing_from, n.finishing_from + n.finishing_over) < hard);
}

Shot PlainShotBecomes(const Striker& he, int percent, const Numbers& numbers) {
  const auto& n = numbers.kind;
  if (!he.has_the_ball || !(he.turned < n.knuckle_turned) || he.has_dropping_or_rising) return kPlainShot;
  return he.has_knuckle && percent < n.knuckle_percent ? kKnuckleShot : kPlainShot;
}

Shot CloseShotBecomes(float ball_height, float distance, int percent, const Numbers& numbers) {
  const auto& n = numbers.kind;
  return ball_height > n.volley_height && distance < n.volley_nearer_than && percent < n.volley_percent ? kVolley : kPlainShot;
}

float WorthOfPlace(float worth, float turned, const Numbers& numbers) {
  const auto& n = numbers.aim;
  const float facing = turned <= n.turned_from ? 1 : turned >= n.turned_to ? 0 : (turned - n.turned_to) / (n.turned_from - n.turned_to);
  return facing * facing * worth;
}

float AimError(int level, float half_goal, const Numbers& numbers) {
  constexpr float kThirdOfTheHalf = 3;
  const float best = float(numbers.aim.level_without_error), at = float(level);
  const float share = at <= 0 ? 1 : at < best ? (at - best) / -best : 0;
  return half_goal / kThirdOfTheHalf * share;
}

}  // namespace pes::carrier_shot
