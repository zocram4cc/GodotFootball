#include "wide.hpp"

#include <cmath>

namespace pes::second_line_search {
namespace {

constexpr int kStyleNine = 9, kStyleTen = 10;  // playing styles by their bits: the hole player and the next

bool IsBallOutWide(WideMoment& moment, const Numbers& numbers) {
  return !(moment.PitchHalfWidth() - numbers.wide_ball_from_touchline_m > std::fabs(moment.Ball().z));
}

bool IsBallDeepInTheirHalf(WideMoment& moment, const Numbers& numbers) {
  const float along = moment.Forward() * moment.Ball().x;
  return !(numbers.wide_ball_past_halfway_m > along) && !(along > moment.EndOfPitch());
}

// Somebody of ours is there already: on the ball's side, not out beyond the inside lane.
bool IsTheFlankTaken(WideMoment& moment) {
  for (int number = 0; number < 11; ++number) {
    Spot at;
    if (!moment.FlaggedMate(number, at)) continue;
    if (SideOf(at.z) == SideOf(moment.Ball().z) && !(std::fabs(at.z) > moment.InsideLane())) return true;
  }
  return false;
}

}  // namespace

bool WideRunIsOn(WideMoment& moment, const Numbers& numbers) {
  return moment.CarriersGradeIsAboveZero() && IsBallOutWide(moment, numbers) && IsBallDeepInTheirHalf(moment, numbers) && !IsTheFlankTaken(moment);
}

Spot WideSpot(WideMoment& moment, const Numbers& numbers) {
  return {0.0f, (moment.InsideLane() - numbers.wide_wanted_inside_lane_m) * SideOf(moment.Ball().z)};
}

bool GoesWide(WideMan& man, WideMoment& moment, const Spot& wanted, const Numbers& numbers) {
  if (!man.MayRunAtAll()) return false;
  if (!man.HasPlayingStyle(kStyleNine) && !man.HasPlayingStyle(kStyleTen)) return false;
  if (!man.OrderLetsHimRun()) return false;
  const Spot he = man.Place();
  if (moment.InsideLane() - numbers.wide_man_inside_lane_m > std::fabs(he.z)) return false;
  if (moment.Forward() * he.x > moment.EndOfPitch() - numbers.wide_man_short_of_end_m) return false;
  if (SideOf(he.z) != SideOf(moment.Ball().z) && std::fabs(he.z) > numbers.wide_other_side_m) return false;
  return man.MayGoTo(wanted);
}

}  // namespace pes::second_line_search
