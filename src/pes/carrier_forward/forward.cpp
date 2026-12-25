#include "forward.hpp"

#include <algorithm>
#include <cmath>

namespace pes::carrier_forward {

namespace {
constexpr float kFullTurn = 360, kHalfTurn = 180;
}

float Signed(float angle) { return std::abs(angle) > kHalfTurn ? angle - (angle < 0 ? -1.0f : 1.0f) * kFullTurn : angle; }

bool IsWorthALook(float squared_distance, const Ways& ways, bool plays_short, const Numbers& numbers) {
  const auto& n = numbers.worth;
  const float nearest = plays_short ? n.nearest_with_instruction : n.nearest;
  if (squared_distance < nearest * nearest || squared_distance > n.farthest * n.farthest) return false;
  if (Signed(ways.to_mate - ways.attack) > n.from_attack) return false;
  const float to_side = Signed(ways.his - ways.attack);
  float course = std::clamp(to_side, 0.0f, n.course_to_side) * (to_side >= 0 ? 1.0f : -1.0f) + ways.attack;
  if (course < 0) course += kFullTurn;
  else if (course >= kFullTurn) course -= kFullTurn;
  return std::abs(Signed(ways.to_mate - course)) <= n.off_his_course;
}

int OpennessNeeded(int attack, float from_attack, bool in_own_half, const Numbers& numbers) {
  const auto& n = numbers.to_feet;
  constexpr int kAtTheBack = 0, kAtTheFront[] = {3, 4};
  if (attack == kAtTheBack) return from_attack > n.across ? n.open_across_at_the_back : n.open_at_the_back;
  if (attack == kAtTheFront[0] || attack == kAtTheFront[1]) return n.open_at_the_front;
  if (from_attack > n.back) return n.open_back_between;
  return !in_own_half && from_attack < n.straight ? n.open_straight_between : n.open_between;
}

bool CanTakeIt(const Receiver& mate, const Numbers& numbers) {
  const auto& n = numbers.to_feet;
  if (mate.turned_from_ball > n.back_to_the_ball && mate.marked_by > n.marked_by) return false;
  return !(mate.turned_from_ball > n.half_turned && (mate.speed >= n.runs || mate.marked_by == n.marked_closely_by || mate.is_stuck));
}

float TurnAllowed(const Passer& he, float distance, const Numbers& numbers) {
  const auto& n = numbers.to_feet;
  if (he.has_one_touch_pass && !he.has_the_ball && distance < n.one_touch_any_side) return kFullTurn;
  if (distance < n.near) {
    if (!he.has_the_ball && he.low_pass > n.low_pass_first_time) return n.turned_first_time;
    if (he.has_the_ball && he.has_time) return n.turned_with_time;
  }
  return n.turned;
}

float TurnAllowedIntoSpace(const Passer& he, float distance_from_him, float speed, const Numbers& numbers) {
  const auto& n = numbers.into_space;
  if (speed > n.runs) return n.turned_running;
  if (distance_from_him < n.near) return n.turned_near;
  return distance_from_him < n.near_first_time && !he.has_the_ball && he.low_pass > n.low_pass_first_time ? n.turned_near : n.turned;
}

float RoomForAHighBall(float distance, const Numbers& numbers) {
  const auto& n = numbers.high;
  const float far = !(distance > n.distance.from) ? 0 : distance < n.distance.to ? (distance - n.distance.from) / (n.distance.to - n.distance.from) : 1;
  const float room = far * n.opponent_more_when_far + n.opponent;
  return room * room;
}

}  // namespace pes::carrier_forward
