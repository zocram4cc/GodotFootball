#include "space.hpp"

namespace pes::carrier_safe_pass {

bool IsHemmedAfterLongPeace(uint32_t frames_unpressed, uint32_t ticks_of_the_wait, float nearest_opponent_squared, const SpaceNumbers& n) {
  return frames_unpressed > ticks_of_the_wait && n.at_his_feet_squared > nearest_opponent_squared;
}

bool IsFarEnoughUp(float from_goal_squared, float forward, float x, float line, const SpaceNumbers& n) {
  if (n.from_own_goal_squared > from_goal_squared) return false;
  if (0.0f <= x * forward) return true;
  return !(line * forward > x * forward);
}

bool IsTooFarToSendAway(float squared_distance, const SpaceNumbers& n) { return squared_distance > n.mate_within_squared; }

bool RunsTheWrongWay(float speed_kmh, float off_attack, const SpaceNumbers& n) {
  return !(n.running_kmh > speed_kmh) && off_attack > n.running_off_attack;
}

bool IsAPlaceToSendHim(const SentAway& s, const SpaceNumbers& n) {
  if (s.off_attack_from_ball >= n.off_attack) return false;
  if (s.openness < n.open_needed || s.difficulty > n.difficulty || s.from_his_facing > n.turned_from_facing) return false;
  if (s.forward * s.ball_x > s.forward * s.place_x) return false;
  return !(s.from_ball_squared > n.from_ball_most_squared) && !(n.from_ball_least_squared > s.from_ball_squared);
}

}  // namespace pes::carrier_safe_pass
