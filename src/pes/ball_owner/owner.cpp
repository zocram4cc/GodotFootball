// PES's 0x1404FE9C0 and 0x1404F4BE0.
#include "owner.hpp"

#include <cstdlib>

namespace pes::ball_owner {
namespace {

bool IsHigh(const Race& race, const Numbers::Race& n) { return race.height > n.high_ball; }

// How much sooner he must be there; none where nothing is open.
std::optional<uint32_t> MarginAsked(const Race& race, uint32_t second, const Numbers::Race& n) {
  const bool in_own_part = !(n.own_part_up_to < race.up_the_pitch);  // PES asks which third: a NaN is its own
  if (!in_own_part && !(race.up_the_pitch < n.middle_up_to)) return std::nullopt;
  uint32_t margin = in_own_part || IsHigh(race, n) ? second : second / 2;
  if (race.he_is_the_keeper) margin += uint32_t(n.keeper_s) * second;
  return race.he_plays_it ? margin / 2 : margin;
}

bool IsUnderTheirHighPass(const Race& race, const Numbers::Race& n) {
  if (!race.last.is_pass || !IsHigh(race, n) || !(race.height_now > n.high_ball)) return false;
  return race.last.side && *race.last.side != race.his_side && race.first_of_the_others.squared_distance_to_him < n.under_a_pass_squared;
}

bool IsAPassNotYetHis(const Race& race, uint32_t second, const Numbers::Race& n) {
  if (!race.last.is_pass || race.he_plays_it || std::abs(int32_t(race.last.ticks_ago)) >= int32_t(second)) return false;
  return race.runs_past_him > n.runs_past_him || race.distance_squared > n.away_squared;
}

bool IsAHighBallForTheirMan(const Race& race, const Numbers::Race& n) {
  return IsHigh(race, n) && !race.he_plays_it && race.distance_of_their_man && *race.distance_of_their_man < race.distance + n.farther_away;
}

}  // namespace

bool IsOpen(const Race& race, uint32_t second, const Numbers& numbers) {
  const auto& n = numbers.race;
  if (race.his_side_has_the_ball) return false;
  const std::optional<uint32_t> margin = MarginAsked(race, second, n);
  if (!margin || !race.first_of_the_others.is_there) return false;
  return IsUnderTheirHighPass(race, n) || IsAPassNotYetHis(race, second, n) || race.first_of_the_others.ticks < float(*margin) + race.his_ticks ||
         IsAHighBallForTheirMan(race, n);
}

std::optional<bool> HasTheBallWithoutARace(const Situation& s, uint32_t second, const Numbers& n) {
  if (s.restarts) return *s.restarts == s.side;
  if (!s.both_reach_it) return s.has_the_ball;
  if (s.side_of_the_man_on_the_ball) return *s.side_of_the_man_on_the_ball == s.side;
  if (s.last.ticks_ago < second / n.pass_counts_second_over) return s.last.is_pass && s.last.side ? *s.last.side == s.side : s.has_the_ball;

  const bool is_looked_at = (s.last.ticks_ago - n.looks_from) % n.looks_every == 0;
  if (!is_looked_at || s.last.is_shot || s.last_is_not_to_be_read) return s.has_the_ball;
  if (s.is_early_and_last_counts) return s.last.side.value_or(0) == s.side;
  return std::nullopt;
}

}  // namespace pes::ball_owner
