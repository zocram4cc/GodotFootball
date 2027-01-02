// The order of the sums is PES's: another one rounds differently.
#include "curve.hpp"

#include <cmath>

#include "../ramp.hpp"

namespace pes::running {
namespace {

// PES's order, not std::clamp's: above the limit first, then the far side. It shows for a limit below nought or one that is none.
float Within(float value, float limit) { return value > limit ? limit : -limit > value ? -limit : value; }

float LeansTowards(float wanted, float now, float limit, float most_a_tick) { return Within(now + Within(wanted - now, most_a_tick), limit); }

float Straightened(float lean, float a_tick, float upright) {
  if (std::abs(lean) < a_tick || std::abs(lean) < upright) return 0;
  return lean - (lean < 0 ? -a_tick : a_tick);
}

}  // namespace

float BendsBy(float turn, float pace, float highest_pace, bool at_ease, float ticks_per_second, const Numbers& numbers) {
  constexpr float kStepsPerSecond = 60;
  const auto& n = numbers.curve;
  const Range& range = at_ease ? n.step_at_ease : n.step;
  const float widest = (range.to - range.from) * Fall(pace, n.slowest_pace, highest_pace) + range.from;
  const float step = Within(std::abs(turn) < n.straight ? 0 : turn, widest);
  if (!(std::abs(kStepsPerSecond / ticks_per_second * step) > std::abs(turn))) return step;  // so too when either is no number
  return Within(turn / (kStepsPerSecond / ticks_per_second), widest);  // it would carry him past his target
}

Bend BendWhileSpeedingUp(const Bend& bend, const Numbers& numbers) {
  const auto& n = numbers.lean;
  return {n.speeding_up_pace, bend.turn < 0 ? -n.speeding_up_step : n.speeding_up_step, bend.steps_per_second, bend.turn};
}

Lean LeanIntoTheCurve(const Lean& now, const Bend& bend, const LeanLimits& limits, int whole_ticks_per_second, const Numbers& numbers) {
  const auto& n = numbers.lean;
  const float step = std::abs(bend.turn) < n.straight ? 0 : bend.step;
  const float share = Within(bend.steps_per_second * step / limits.full_at_perS, 1.0f) *
                      (Rise(bend.pace, n.pace.from, n.pace.to) * n.more_when_fast + n.slow_share);
  const float ticks = float(whole_ticks_per_second) * n.reached_in_s;
  return {LeansTowards(-(share * limits.legs), now.legs, limits.legs, limits.legs / ticks),
          LeansTowards(-(share * limits.chest), now.chest, limits.chest, limits.chest / ticks)};
}

Lean StraightenUp(const Lean& now, float ticks_per_second, const Numbers& numbers) {
  const auto& n = numbers.lean;
  const float a_tick = n.straightens_perS / ticks_per_second;
  return {Straightened(now.legs, a_tick, n.upright), Straightened(now.chest, a_tick, n.upright)};
}

}  // namespace pes::running
