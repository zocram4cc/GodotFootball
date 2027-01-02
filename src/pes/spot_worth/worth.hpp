// What a ball played towards a spot is worth to a man, 0 to 100 (0x14059A1F0's rules). No address of PES's here. Metres; x along the pitch,
// z across it; `onward` is x along the side's attacking direction.
#pragma once

namespace pes::spot_worth {

inline constexpr float kStep = 4.0f, kAside = 3.5f;  // the points looked at: so far on, so far to each side
inline constexpr int kSteps = 3;
inline constexpr float kBallFrom = 13.0f, kBeforeBox = 10.0f;
inline constexpr float kPlaceShare = 20.0f, kPlaceAlways = 30.0f, kMost = 100.0f, kBonus = 20.0f;
inline constexpr float kNearBall = 20.0f, kFarBall = 60.0f, kBallFade = -40.0f;
inline constexpr float kPostRoom = 2.0f, kBeyondBoxLine = 4.0f;
inline constexpr float kProbeLength = 60.0f, kProbeWidth = 50.0f;

// How much the point's place across the pitch may add: more the further on the ball is.
inline float PlaceWeight(float ball_onward, float box_depth) {
  const float full = box_depth - kBeforeBox;
  float t = 0.0f;
  if (!(kBallFrom >= ball_onward)) t = !(ball_onward >= full) ? (ball_onward - kBallFrom) / (full - kBallFrom) : 1.0f;
  return t * kPlaceShare + kPlaceAlways;
}
// All of it within the goal's width (the pitch's +0x08), none at the box's side.
inline float Central(float wide, float goal_half_width, float box_half_width) {
  if (goal_half_width >= wide) return 1.0f;
  if (!(wide >= box_half_width)) return (wide - box_half_width) / (goal_half_width - box_half_width);
  return 0.0f;
}
// All of it within 20 m of the ball, none at 60.
inline float ByBallDistance(float away) {
  if (kNearBall >= away) return 1.0f;
  if (!(away >= kFarBall)) return (away - kFarBall) / kBallFade;
  return 0.0f;
}
// Two bonuses for a point in the box.
inline float InBox(float score, float wide, float onward, float goal_half_width, float box_half_width, float box_depth) {
  if (goal_half_width + kPostRoom > wide && onward > box_depth) score += kBonus;
  if (wide > goal_half_width && box_half_width > wide && onward > box_depth + kBeyondBoxLine) score += kBonus;
  return score;
}
inline float Held(float score) {
  if (score > kMost) return kMost;
  return 0.0f > score ? 0.0f : score;
}

}  // namespace pes::spot_worth
