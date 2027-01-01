// A point by the goal a man goes for, as far as he can reach (0x14058EEE0's rules). No address of PES's here. Metres, degrees; y up.
#pragma once

namespace pes::goal_point {

inline constexpr float kHalfHeight = 0.5f, kPostNear = 1.0f, kPostFar = 0.7f, kShortOfLine = 1.0f;
inline constexpr float kPercent = 0.01f, kPer = 1.8f, kReach = 1.9749999f;  // of an ability of his (OPEN which)

// Whether the bearing's side and the man's half make it the far post.
inline bool Crossing(float bearing, float his_x) { return 180.0f > bearing ? his_x > 0.0f : 0.0f > his_x; }
// A bearing back down the pitch turns the point to the other side.
inline bool OtherSide(float bearing) { return !(bearing < 90.0f) && 270.0f > bearing; }

}  // namespace pes::goal_point
