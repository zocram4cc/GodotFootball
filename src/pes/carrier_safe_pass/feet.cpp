#include "feet.hpp"

#include <cmath>

namespace pes::carrier_safe_pass {

bool IsHemmedIn(int room, uint32_t in_the_second_ring, const FeetNumbers& n) {
  return room == 0 || (room == n.little_room && in_the_second_ring >= uint32_t(n.hemmed_in_by));
}

bool IsAskedHowFarHeMayTurn(uint32_t in_the_first_ring, int openness, float distance, const FeetNumbers& n) {
  return in_the_first_ring < uint32_t(n.asks_not_with) || openness < n.openness_asks_not_of || !(n.asks_not_within > distance);
}

float HowFarHeMayTurn(const Turning& t, const FeetNumbers& n) {
  const float slow = n.slow_kmh >= t.speed_kmh ? 1.0f
                     : t.speed_kmh < n.fast_kmh ? (t.speed_kmh - n.fast_kmh) / (n.slow_kmh - n.fast_kmh)
                                                : 0.0f;
  const float near = n.near_m >= t.distance ? 1.0f : t.distance < n.far_m ? (t.distance - n.far_m) / (n.near_m - n.far_m) : 0.0f;
  float turn = slow * n.turn_for_slow + n.turn_base + near * n.turn_for_near;
  if (t.openness == 4) turn += n.turn_open;
  else if (t.openness == 5) turn += n.turn_wide_open;
  if (t.in_danger) turn = n.turn_in_danger;
  if (t.to_the_keeper) return n.turn_to_the_keeper;
  if (turn > n.turn_most) return n.turn_most;
  return n.turn_least > turn ? n.turn_least : turn;
}

bool TurnsAgainstHisBody(float body_off_attack, float body_off_facing, const FeetNumbers& n) {
  return !(n.body_against_attack <= body_off_attack) && body_off_facing > n.body_off_facing;
}

float HowNearTheMateMayBe(bool keeper, const FeetNumbers& n) { return keeper ? n.nearest_keeper : n.nearest; }

float HowFarTheMateMayBe(bool backwards, const Backwards& b, int team_mode, const FeetNumbers& n) {
  float farthest = n.farthest;
  if (backwards) {
    if (b.from_his_facing > n.back_turned_far && b.openness <= n.openness_back_far) farthest = n.farthest_back;
    else if (b.ball_up_the_pitch > 0.0f) farthest = n.farthest_back;
    else if (b.keeper && b.openness >= 5) farthest = n.farthest_keeper_wide_open;
  }
  return team_mode >= n.attacking_all_out ? n.farthest_back : farthest;
}

float OpponentsReach(float distance, bool near_own_goal_or_keeper, const FeetNumbers& n) {
  const float near = near_own_goal_or_keeper ? n.reach_near_goal : n.reach_else;
  const float far = near_own_goal_or_keeper ? n.reach_near_goal_far : n.reach_else_far;
  const float part = distance * n.reach_part;
  if (part > far) return far;
  return near > part ? near : part;
}

float RoomAskedBesideHisOwn(float mate_up_the_pitch, bool backwards, bool keeper, const FeetNumbers& n) {
  if (mate_up_the_pitch > 0.0f) return backwards ? n.room_ahead_over_backwards : 0.0f;
  return keeper ? n.room_behind_halfway_keeper : n.room_behind_halfway;
}

bool IsFreerThanHim(int mates_room, int his_room, float distance, bool hemmed_in, bool backwards, const FeetNumbers& n) {
  if (his_room >= mates_room) return false;
  if (mates_room > n.freer_enough_near) return true;
  if (distance > n.freer_near) return false;
  return hemmed_in || !backwards;
}

int OpennessNeededAtFeet(bool hemmed_in, bool turning_little, bool keeper, const FeetNumbers& n) {
  if (keeper) return n.open_needed_keeper;
  return hemmed_in && turning_little ? n.open_needed_hemmed_ahead : n.open_needed;
}

float WidthOfTheWay(float distance, const FeetNumbers& n) {
  const float width = distance / n.way_per_distance;
  if (width > n.way_widest) return n.way_widest;
  return n.way_narrowest > width ? n.way_narrowest : width;
}

bool IsPreferredByOwnGoal(const Candidate& best, const Candidate& mate, const FeetNumbers& n) {
  if (best.openness != mate.openness) return best.openness < mate.openness;
  if (best.nearest_of_own_side > mate.nearest_of_own_side) return true;
  if (!(n.same_room > std::fabs(best.nearest_of_own_side - mate.nearest_of_own_side))) return false;
  return mate.up_the_pitch > best.up_the_pitch;
}

}  // namespace pes::carrier_safe_pass
