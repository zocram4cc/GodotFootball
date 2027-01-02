#include "press.hpp"

#include <algorithm>

namespace pes::defender_press {

bool StaysWithTheCarrier(const Chaser& he, const Numbers& numbers) {
  if (he.is_out_of_it) return false;
  if (!he.is_on_the_ball && (he.waits || !he.guards_the_goal || he.keeper_had_it)) return false;
  const float near = (he.already_his_man ? numbers.first.already_his_man_adds : 0) + numbers.first.near_the_carrier;
  return he.to_the_carrier_squared < near * near;
}

bool IsInReach(const Reach& at, const Will& will, Reason reason, const Numbers& numbers) {
  const auto& n = numbers.who;
  const bool top = will.level == 6, all_out = will.gegenpress || (will.chases_the_game && will.long_enough);
  float within = will.chases_the_game || will.gegenpress ? n.within_all_out : at.tight_marking ? n.within_tight_marking : will.most_aggressive ? n.within_aggressive : n.within;
  if (at.already_he) within += n.already_he_adds;
  if (at.from_the_carrier > within || !(all_out || at.is_past_the_carrier)) return false;  // PES turns away only one farther: a NaN goes on
  float near = within;
  if (will.attack_level >= 3) near = std::max(within, n.near_enough_aggressive);
  else if (reason != kShutIn) near = top || will.most_aggressive ? n.near_enough_aggressive : n.near_enough;
  return !(at.from_the_carrier > near) || at.carrier_runs_at_him || all_out;
}

Line LineOfTheSecond(Line first, bool help_is_wanted) {
  if (first == kDefence) return kMidfield;
  return first == kMidfield || (first == kAttack && help_is_wanted) ? kAttack : kNoLine;
}

bool LineMayGo(Line line, const Will& will, bool has_track_back) {
  if (line == kDefence) return false;
  if (line != kAttack || will.level == 6 || will.gegenpress || will.most_aggressive) return true;
  return has_track_back || will.attack_level > 2;
}

}  // namespace pes::defender_press
