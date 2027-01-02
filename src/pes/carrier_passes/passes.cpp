// The order of the sums is PES's (0x1421174F0, 0x142118700): another one rounds differently.
#include "passes.hpp"

#include <algorithm>

namespace pes::carrier_passes {

// A NaN stays one, as in PES.
float Rise(float x, const Band& band) {
  if (x <= band.from) return 0;
  return x >= band.to ? 1 : (x - band.from) / (band.to - band.from);
}
float Fall(float x, const Band& band) {
  if (x <= band.from) return 1;
  return x >= band.to ? 0 : (x - band.to) / (band.from - band.to);
}

int OpennessOf(float room, const Numbers& numbers) {
  int openness = 0;
  for (const float from : numbers.lane.openness) openness += room >= from;
  return openness;
}
int WayOf(float from_attack, const Numbers& numbers) { return from_attack <= numbers.way.forward ? 0 : from_attack <= numbers.way.across ? 2 : 1; }
int SideOfHim(float from_his_facing, const Numbers& numbers) { return from_his_facing <= numbers.way.ahead ? 3 : from_his_facing <= numbers.way.side ? 4 : 5; }

float DifficultyOf(const Passer& he, float distance, float from_his_facing, const Numbers& numbers) {
  const auto& n = numbers.difficulty;
  float first_time = 0;
  if (he.first_time) {
    const float speed = Rise(he.ball_speed, n.ball_speed), fast = speed * speed;
    first_time = Fall(he.ball_turned, n.ball_turned) * fast + Rise(distance, n.distance) * fast;
    if (he.has_one_touch_pass) first_time *= n.with_one_touch_pass;
  }
  const float in_a_run = he.is_marked ? Rise(he.speed, n.own_speed) : 0;
  const float sum = first_time * n.first_time + in_a_run * n.in_a_run + Rise(from_his_facing, n.turned) * n.to_turn + Rise(he.ball_height, n.ball_height);
  const float badly = he.passes_like_the_best ? 0 : Fall(he.low_pass, n.low_pass);
  return (badly * n.with_a_bad_low_pass + n.with_any_low_pass) * sum;
}

float RoomLeft(float along, float off, float counts, float difficulty, const Numbers& numbers) {
  const auto& n = numbers.lane;
  const auto above_zero = [](float x) { return x > 0 ? x : 0.0f; };  // 0 for a NaN, as PES's maxss
  const float way = above_zero(along - n.own_width);
  float reach = std::min(along * n.reach_at_most, way * way * n.reach_grows) * (counts * counts);
  if (difficulty > 1) reach *= difficulty + 1;
  return above_zero(off - n.own_width) / reach * n.percent;
}

}  // namespace pes::carrier_passes
