// The goalkeeper while he thinks, as PES's memory has him: what the adapters of keeper_rush and keeper_save share.
#pragma once
#include <cstddef>
#include <cstdint>

#include "defence_memory.hpp"

namespace pes::keeper {

struct Answer {  // what he will do
  uint64_t unknown_00;
  int32_t order, unknown_0C;
  uint32_t rival;  // the opponent he races for a loose ball
};
static_assert(offsetof(Answer, order) == 0x08 && offsetof(Answer, rival) == 0x10);

struct Thinks {  // what he knows
  uint32_t frame, player;
  uint8_t unknown_08[0x20];
  uint64_t order;  // of somebody at a pad
  uint64_t tables, teams, motions;
};
static_assert(offsetof(Thinks, order) == 0x28 && offsetof(Thinks, teams) == 0x38 && offsetof(Thinks, motions) == 0x40);

// In his own memory.
inline constexpr uint64_t kMemoryCatchWorkedOut = 0x1304;  // the frame of that
inline constexpr uint64_t kMemoryCatchTime = 0x1308, kMemoryCatchKind = 0x1312, kMemoryMayDeflectWide = 0x1322, kMemoryOpponentIsUnsure = 0x1329, kMemoryOpponentFrames = 0x132C,
                          kMemorySnaps = 0x133A, kMemoryCatchesFast = 0x1390, kMemoryIsAfterTheBall = 0x139B, kMemoryIsOut = 0x13A2;  // INF but for the last
// In the command to his body.
inline constexpr uint64_t kCommandRun = 0x8D4;
inline constexpr int kRunHard = 0x19;  // INF

// Playing styles of goalkeepers, by their bit.
inline constexpr uint64_t kGiftsStyles = 0x48;
inline constexpr int kOffensiveKeeper = 19, kDefensiveKeeper = 20;

inline constexpr uint64_t kAnalysisFromTheBall = 0x247D4, kAnalysisBallInBox = 0x251FA;  // the last INF
inline constexpr uint64_t kFieldHalfAcross = 0x04, kFieldGoalHalfWidth = 0x08, kFieldBarHeight = 0x0C, kFieldGoalAreaLine = 0x10;  // 34.06, 3.66, 2.44, 47.06 m
inline constexpr int8_t kPreJump = 0x47;

// Somebody at a pad has him: PES looks for the first pad with his number.
inline bool HasAPad(uint32_t player) {
  constexpr int kPadCount = 24;
  constexpr uint64_t kPadBytes = 0x74, kPadPlayer = 0x20;
  const uint64_t pads = At<uint64_t>(defence::Main() + defence::kMainPads);
  for (int nth = 0; nth < kPadCount; ++nth)
    if (At<uint32_t>(pads + nth * kPadBytes + kPadPlayer) == player) return true;
  return false;
}
// Frames until each is at the ball stand in the place of the distance.
inline float TimeOf(const defence::Nearest& man) { return man.distance_squared; }

}  // namespace pes::keeper
