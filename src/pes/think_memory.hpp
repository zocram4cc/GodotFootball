// PES's memory of one man's think: what every part of it is handed, and where his own record keeps what. Shared by the adapters of think_cadence and
// the modules of the think.
#pragma once
#include <cstddef>
#include <cstdint>

#include "keeper_memory.hpp"

namespace pes::think {

using namespace pes::defence;
using pes::keeper::kAnalysisFromTheBall;
using Turn = pes::keeper::Thinks;  // what every part of a man's think is handed

// The man's own record (`P` in the adapters).
inline constexpr uint64_t kManPlayer = 0x18, kManTeams = 0x7E0;
inline constexpr uint64_t kManBallBrain = 0x980, kBrainIsOn = 0x10;  // the brain for the man at the ball
inline constexpr uint64_t kManLastOrderFrame = 0xA364, kManLastOrder = 0xA390;
// What he has been told (`A`): the order as his motion reads it, this many bytes; its first word is the action.
inline constexpr uint64_t kToldOrder = 0x874, kOrderBytesKept = 0x874, kOrderMotion = 0x04, kOrderPace = 0x50, kOrderPaceLevel = 0x5C, kToldPreSave = 0xFDA;

inline constexpr uint64_t kTeamReactionDelay = 0x6A4;  // frames he still waits, by number (written by 0x1405027A0)
inline constexpr uint64_t kTeamHasThought = 0x8C;       // set by the side's own think (0x1404F6D19)
inline constexpr uint64_t kTeamUnknownB6DE = 0xB6DE, kMotionUnknown145 = 0x145, kPlayerAiUnknown12C8 = 0x12C8;  // OPEN
inline constexpr uint64_t kEventTick = 0x10, kEventName = 0x04;
inline constexpr uint64_t kMatchTaker = 0x173C, kMatchStopReason = 0x1574;
inline constexpr uint64_t kManBody = 0x7D8, kMotionClip = 0x18;
inline constexpr int kThrowInRestart = 2, kPenaltyRestart = 6;
inline constexpr int kShot = 5, kShootOutPeriod = 9;

// The first of the 24 controllers that steers him or stands for him, or none.
inline const pes::carrier::Controller* PadOf(uint32_t player) {
  const uint64_t pads = At<uint64_t>(Main() + kMainPads);
  for (int i = 0; i < pes::carrier::kControllers; ++i)
    if (const auto& pad = At<pes::carrier::Controller>(pads + i * sizeof(pes::carrier::Controller)); pad.player == player) return &pad;
  return nullptr;
}

// A button's byte as PES's controls report it: codes from the first on are none; the top bit is no part of one.
inline constexpr uint8_t kNoButtonFrom = 0xF8, kButtonCodeBits = 0x7F;

}  // namespace pes::think
