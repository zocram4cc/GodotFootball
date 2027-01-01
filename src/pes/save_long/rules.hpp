// Can the goalkeeper throw himself at an opponent's strike and block it: the rules, each named after what it tests. Distances in metres, angles in
// degrees, times in frames.
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::save_long {

// How much of the gift counts: nothing up to 40, all of it from 99.
inline float GiftShare(uint8_t gift) {
  const Numbers& n = kNumbers;
  const float value = float(gift);
  if (!(n.gift_from < value)) return 0.f;
  if (!(value < n.gift_full)) return 1.f;
  return (value - n.gift_from) / n.gift_span;
}

// A mate's touch is still to come (0: his motion names no frame).
inline bool TouchStillToCome(uint16_t now, uint16_t touch) { return touch == 0 || !(touch < now); }

// The mate is nearer the ball than their man and sooner at it than their soonest: the ball is his.
inline bool MateIsNearerAndSooner(float mate_to_ball, float theirs_to_ball, float their_time, float mate_time) {
  return theirs_to_ball > mate_to_ball && their_time > mate_time;
}

// The mate stands at their man, nearer me than that man: is their man farther from me than the mate and behind him?
inline bool ManIsBehindMate(float to_mate, float to_theirs) { return to_theirs > to_mate; }
inline bool SameLine(float angle_between) { return kNumbers.same_line_deg > angle_between; }

// Am I close to where he strikes and in the way it goes? `any` is the widest distance, which needs the narrowest angle.
struct Reaches {
  float near, middle, any;
};
inline bool InTheWayOfHisStrike(const Reaches& reach, float squared_from_strike, float off_deg) {
  const Numbers& n = kNumbers;
  if (reach.near * reach.near > squared_from_strike && n.near_deg > off_deg) return true;
  if (reach.middle * reach.middle > squared_from_strike && n.middle_deg > off_deg) return true;
  return reach.any * reach.any > squared_from_strike && n.any_deg > off_deg;
}

// The ball already rolling: how near to its spot I must be.
inline bool NearTheRollingBall(float squared, float off_deg) {
  const Numbers& n = kNumbers;
  const float reach = n.roll_line_deg > off_deg ? n.roll_near_straight_m : n.roll_near_m;
  return reach * reach > squared;
}

// 0 within a metre of the ball, 1 from six metres.
inline float FarShare(float to_ball) {
  const Numbers& n = kNumbers;
  if (!(n.far_from_m < to_ball)) return 0.f;
  if (!(to_ball < n.far_full_m)) return 1.f;
  return (to_ball - n.far_from_m) / n.far_span_m;
}

// Seconds to whole frames, rounded.
inline float Frames(float per_second, float seconds) { return float(uint32_t(int64_t(per_second * seconds + 0.5f))); }

// The strike comes too late to throw myself at it now.
inline bool StrikeTooFarOff(uint32_t frames_a_second, float least, float wait, uint16_t until) {
  const float always = float(frames_a_second / uint32_t(kNumbers.always_divisor)) + least;
  const float most = always > wait ? always : wait;
  return uint16_t(uint8_t(int64_t(most))) < until;
}
inline bool StrikeAtOnce(float least, uint16_t until) { return uint16_t(uint8_t(int64_t(least))) > until; }

// Wrapped to (-180, 180].
inline float WrapOnce(float degrees) {
  if (!(std::abs(degrees) > 180.f)) return degrees;
  const float way = 0.f > degrees ? -1.f : 1.f;
  return degrees - way * 360.f;
}

// Near the line from the ball to goal the keeper may be farther from the ball only when he is still.
inline bool WellInTheCone(float cone, float off_ball_line) { return cone * kNumbers.cone_share > off_ball_line; }

// A loose ball of a clever keeper: on the frames of a cycle of 100 that fall below his gift less 40 he does not go.
inline bool HoldsBackThisFrame(uint32_t frame, uint8_t gift) {
  const uint32_t at = frame % uint32_t(kNumbers.frame_cycle);
  return int32_t(at - 1) < int32_t(uint32_t(gift) - uint32_t(kNumbers.gift_from));
}
inline float ReachAtALooseBall(float gift_share) {
  const Numbers& n = kNumbers;
  const float less = n.reach_m - gift_share * n.touch_gift_less_m;
  return n.touch_least_m > less ? n.touch_least_m : less;
}

}  // namespace pes::save_long
