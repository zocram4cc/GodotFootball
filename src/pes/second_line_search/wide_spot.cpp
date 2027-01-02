#include "wide_spot.hpp"

#include <cmath>

namespace pes::second_line_search {
namespace {

float WideFrom(WideSpotAsks& ask, const WideSpotNumbers& numbers) {
  return (ask.PitchLine1C() - ask.PitchLine14()) * numbers.wide_percent / 100.0f + ask.PitchLine14();
}

// Nobody of ours is on this flank between me and the goal, running or standing still.
bool IsAMateOnTheFlank(WideSpotAsks& ask, float wide_from, float pace, const WideSpotNumbers& numbers) {
  const float my_side = SideOf(ask.MyZ());
  for (int place = 0; place < 11; ++place) {
    int man = 0;
    if (!ask.NextMate(place, man)) continue;
    const Spot mate = ask.MatePlace(man);
    if (wide_from > std::fabs(mate.z)) continue;
    if (!ask.Past(ask.TheirLine(), mate.x, numbers.mate_line_slack_m)) break;
    if (SideOf(ask.MatePlace(man).z) != my_side) continue;
    if (std::fabs(ask.MyZ()) > std::fabs(ask.MatePlace(man).z)) continue;
    const int order = ask.MatesOrder(man);
    if (ask.IsRunning(man) || order == numbers.order_that_takes) return true;
    if (ask.MateOffHeading_deg(numbers.mate_step / ask.FramesASecond()) > numbers.mate_off_heading_deg) continue;
    const float speed = ask.MateSpeed(numbers.mate_step / ask.FramesASecond());
    if (!(pace * numbers.mate_fast_share > speed)) return true;  // a speed that is no number takes the flank, as in PES
  }
  return false;
}

}  // namespace

bool MayRunOutWide(WideSpotAsks& ask, const WideSpotNumbers& numbers) {
  if (ask.MyOrder() == numbers.order_that_may) {
    const int word = ask.MyWord290();
    if (word == 2 || word == 4) return true;
  }
  const float wide_from = WideFrom(ask, numbers);
  if (wide_from > std::fabs(ask.Wanted().z)) return true;
  const float toward_his_side = 0.0f < ask.MyZ() ? 0.0f : 180.0f;
  if (std::fabs(ask.Difference_deg(toward_his_side, ask.PathAngle4_deg())) > numbers.path_off_side_deg) return true;
  if (numbers.near_ball_across_m > std::fabs(ask.Ball().z - ask.Wanted().z) &&
      !ask.Past(ask.Ball().x, ask.Wanted().x, numbers.past_ball_slack_m))
    return false;
  ask.ReadSideDirection();
  const float pace = ask.PaceOf(numbers.pace);
  if (IsAMateOnTheFlank(ask, wide_from, pace, numbers)) return false;

  if (!ask.Past(ask.EndAlong(), ask.Wanted().x, numbers.end_slack_m)) return true;
  const float ball_z = ask.Ball().z;
  const float spot_side = 0.0f > ask.Wanted().z ? -1.0f : 1.0f;
  if (SideOf(ball_z) != spot_side && std::fabs(ball_z) > ask.PitchLine14() &&
      numbers.other_side_near_m > std::fabs(ask.MyZ() - ask.Wanted().z))
    return false;
  const bool path_turns_little = numbers.path_turn_deg > std::fabs(ask.Difference_deg(ask.PathAngle8_deg(), ask.PathAngle4_deg()));
  // No number across passes both, as in PES.
  if (!path_turns_little && !(std::fabs(ask.MyZ()) > std::fabs(ball_z))) return true;
  return !(wide_from > std::fabs(ball_z));
}

}  // namespace pes::second_line_search
