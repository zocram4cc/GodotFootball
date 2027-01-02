// May the man with the ball be given the runner who has set off from the second line or beyond (0x14059FD70's rules). No address of PES's here.
#pragma once
#include <cstdint>

namespace pes::runner_served {

inline constexpr uint32_t kSecondLine = 0x1E, kCounter = 0x1F, kNoConcept = 0x30;
inline constexpr int kNoteBarred = 3;
inline constexpr float kRunUnderWay_s = 0.2f;
inline constexpr float kRunnerMargin = -15.0f, kHolderMargin = -12.0f;  // of the offside question, metres
inline constexpr float kHolderFacing_deg = 135.0f;
inline constexpr float kShortOfLine = 5.0f, kBeyond = 5.0f, kFrontLength = 90.0f, kRoundLength = 180.0f, kRoundWidth = 7.0f;

// The probe ahead of the man with the ball is as wide as he is from their line, at least 5 m, and 5 more.
inline float FrontWidth(float from_line) { return (kShortOfLine > from_line ? kShortOfLine : from_line) + kBeyond; }

}  // namespace pes::runner_served
