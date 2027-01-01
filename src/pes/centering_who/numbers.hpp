// The numbers of 0x140617CA0, PES's own. Distances in metres. A man's value is his distance to the spot with these added: the lowest wins.
#pragma once

#include <cstdint>

namespace pes::centering_who {

inline constexpr int32_t kNearPost = 0, kFarPost = 2, kNowhere = 5;

// Whether a mate already has the spot.
inline constexpr float kSameLine_m = 4.5f, kShoulderToShoulder_m = 2.5f, kOwnRunCounts_m = -5.0f;

// The first choice, for the spot 0x140619000 gave.
inline constexpr float kAlreadyRunning = -7.5f, kForwardOutOfTheBox = -7.0f, kFarPostMan = -15.0f, kGoodSide = -4.0f;
inline constexpr uint8_t kRecordAtLeast = 9;  // of the player's record (0x140A580A0), for kAlreadyRunning

// The second choice, for the other spot.
inline constexpr float kAlreadyRunningOther = -5.0f, kFarPostManOther = -7.0f, kGoodSideOther = -5.0f;

// Who else is about: the analysis' list of the ball's side.
inline constexpr float kBehindAMate = 10.0f, kOnTopOfHim2 = 100.0f, kPastTheTouchline_m = 3.0f, kSameGroup_m = 12.0f;

// Near or far of the middle.
inline constexpr float kOffTheMiddle_m = 5.0f, kAboutTheMiddle_m = 3.5f;

// Between the two best.
inline constexpr float kCloseCall = 5.0f, kNotEvenClose = 10.0f, kWideOfTheGoal_m = 13.0f;

}  // namespace pes::centering_who
