// The order of the divisions is PES's (0x140A6BCA0): another one rounds differently.
#include "clock.hpp"

namespace pes::match_periods {
namespace {

using match_steps::Reason;
using restart::Restart;

uint16_t WeightOf(const Interruption& stop) {
  if (stop.brings_change) return kAddedFor.change;
  switch (stop.reason) {
    case Reason::kGoal: return kAddedFor.goal;
    case Reason::kBallOut:
      switch (stop.restart) {
        case Restart::kThrowIn: return kAddedFor.throw_in;
        case Restart::kGoalKick: return kAddedFor.goal_kick;
        case Restart::kCorner: return kAddedFor.corner;
        default: return 0;
      }
    case Reason::kFoul: return stop.restart == Restart::kPenalty ? kAddedFor.penalty : kAddedFor.free_kick;
    default: return 0;
  }
}

uint16_t WeightOfHalf(Period period) {
  if (period == Period::kSecondHalf) return kWeightOfSecondHalf;
  return IsHalf(period) ? kWeightOfOtherHalves : 1;
}

}  // namespace

float UnitsPerFrame(const Speed& speed, float frames_per_second) {
  return kMatchSecondsPerSecond / ((speed.minutes / (speed.unknown_5C * (kUnitsPerSecond / frames_per_second))) / speed.unknown_60);
}

bool IsHalf(Period period) {
  return period == Period::kFirstHalf || period == Period::kSecondHalf || period == Period::kExtraFirstHalf || period == Period::kExtraSecondHalf;
}
bool IsExtraHalf(Period period) { return period == Period::kExtraFirstHalf || period == Period::kExtraSecondHalf; }
float LengthOf(Period half) { return IsExtraHalf(half) ? kExtraHalf_units : kHalf_units; }

uint16_t FramesAdded(const Interruption& stop, Period period, float clock, float added, uint32_t frames_per_second) {
  const bool half_goes_on = added < kMostAdded_units && clock > 0 && clock < LengthOf(period);
  const bool is_counted = half_goes_on && ((IsHalf(period) && stop.is_placing) || stop.brings_change);
  uint16_t weight = 0;
  if (stop.is_treatment && stop.is_placing) weight = kAddedFor.change;
  else if (is_counted) weight = WeightOf(stop);
  return uint16_t(uint16_t(frames_per_second) * uint16_t(weight * WeightOfHalf(period))) / kWeightsPerSecond;
}

float NoMoreThanTheMost(float added) { return added > kMostAdded_units ? kMostAdded_units : added; }

bool IsTimeUp(float clock, float added, bool is_extra_half) {
  constexpr float kMinute_units = kUnitsPerSecond * kSecondsPerMinute;
  const float whole_minutes = float(uint16_t(int64_t(added / kMinute_units))) * kSecondsPerMinute * kUnitsPerSecond;
  return clock >= (is_extra_half ? kExtraHalf_units : kHalf_units) + whole_minutes;
}

}  // namespace pes::match_periods
