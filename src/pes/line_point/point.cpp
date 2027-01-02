// 0x14059B180.
#include <cmath>

#include "../angles.hpp"
#include "numbers.hpp"
#include "point.hpp"

namespace pes::line_point {

void PointOnTheLine(Match& match, Vec3& out, uint32_t man) {
  constexpr int kNamesAChannel = 30;
  out = {};
  const int side = man >= kTeamSize && man < kPlayers;
  const uint32_t number = man < kPlayers ? man % kTeamSize : 0;

  const float frames = float(int64_t(match.FpsAsFloat() * kNumbers.ahead_s + 0.5f));
  const Vec3 at = match.Position(man), moves = match.MovePerTick(man);
  const Vec3 ahead{frames * moves.x + at.x, frames * moves.y + at.y, frames * moves.z + at.z};

  out.x = match.OffsideLine(side ^ 1);
  int32_t channel = kOwnLane;
  if (match.RunKind(number) == kNamesAChannel) channel = match.ChannelOf(number);

  switch (channel) {
    case kOwnLane: {
      out.z = ahead.z;
      const bool may = match.MayStepOff(man);
      const float back = Wrapped(match.BearingOfLineWith(man) + 180.0f);
      const bool not_now = match.MayNotStepOff(man);
      if (may && !not_now) match.Step(out, Wrapped(back), kNumbers.free_step_m);
      break;
    }
    case kDrawnIn: {
      const float half = match.GoalAreaHalfWidth();
      const float across = std::abs(ahead.z);
      if (half > across) {  // a place that is no number goes on, as PES
        out.z = ahead.z;
        break;
      }
      const float held = across < half ? across : half;
      const float far = held + kNumbers.wide_of_goal_area_m;
      float share = 0.0f;
      if (!(half >= across)) share = !(across >= far) ? (across - half) / (far - half) : 1.0f;
      const float sign = 0.0f > ahead.z ? -1.0f : 1.0f;
      out.z = (sign * held) * (share * 100.0f) / 100.0f + 0.0f;
      break;
    }
    case kByTheTouchline: {
      const float sign = 0.0f <= ahead.z ? 1.0f : -1.0f;
      out.z = (match.HalfWidth() - kNumbers.in_from_touch_m) * sign;
      break;
    }
    case kBesideTheGoalArea: {
      const float sign = 0.0f <= ahead.z ? 1.0f : -1.0f;
      out.z = (match.GoalAreaHalfWidth() + kNumbers.beside_goal_area_m) * sign;
      break;
    }
    case kByTheBall: {
      const float ball_side = match.ChannelSide(number);
      const float z = ball_side * kNumbers.ball_side_share_m + match.Ball().z;
      out.z = z;
      const float edge = match.HalfWidth() - kNumbers.most_in_from_touch_m;
      if (std::abs(z) > edge) out.z = edge * (0.0f <= z ? 1.0f : -1.0f);
      const float his = match.Position(man).z;
      const float his_side = 0.0f > his - match.Ball().z ? -1.0f : 1.0f;
      if (his_side == ball_side && std::abs(his) > edge) out.z = his;  // already wider than that on the side asked for
      break;
    }
    default: break;
  }
  match.KeepOnThePitch(out, ahead);
}

}  // namespace pes::line_point
