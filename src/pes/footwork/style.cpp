#include "style.hpp"

namespace pes::footwork {

using runner::Style;

bool IsAtHisFeet(const Ball& ball, float his_height, const StyleNumbers& numbers) {
  const bool is_near = ball.angle < numbers.ball_ahead && ball.distance < numbers.ball_within && ball.height < his_height * numbers.ball_lower_than;
  // Asked as PES asks it: a NaN speed leaves the word to the way, and a NaN way says no.
  return is_near && (numbers.ball_runs_away_kmh > ball.speed_kmh || ball.way_off_his > numbers.ball_ahead);
}

Choice StyleWithoutTheBall(const Run& run, const StyleNumbers& numbers) {
  if (run.out_of_play) return {Style::kOutOfPlay, false};
  if (run.energy < numbers.tired_below) return {Style::kTired, false};
  if (run.runs_up) return {Style::kPlain, false};
  const bool wants_more = run.wanted_pace > run.pace + numbers.wants_more || run.sprints;
  if (!wants_more || !run.may_speed_up || !(run.pace < run.highest_pace * numbers.below)) return {Style::kPlain, true};
  return {Style::kSpeedsUp, run.pace >= run.highest_pace * numbers.surely_below};
}

}  // namespace pes::footwork
