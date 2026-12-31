// PES's memory that the adapters of the runs share: what the manager (0x140525530) hands a kind of run, and where a team says what each man does.
#pragma once
#include <cstddef>
#include <cstdint>

#include "../pes_call.hpp"

namespace pes::runs {

using pes::At;

inline constexpr uint64_t kTeamStates = 0xA2A0;  // what each man of the team is doing, by his number in it
inline constexpr uint64_t kSelectorAction = 0x11C;  // of a kind of run: the action it gives

// What a run is told to do, by each man's number in the team: the history of his actions; and his body.
inline constexpr uint64_t kTeamHistory = 0xA2CC, kHistoryBytes = 0x34, kHistorySince = 0x04, kHistoryNow = 0x08, kBodyX = 0x55C, kBodyAction = 0x5D0;
inline constexpr uint32_t kPassGet = 5;

inline constexpr uint64_t kTeamBytes = 0xC200;  // of a team's block, as far as a run writes it

// An ability of a man's (OPEN which) that says how soon after something a run of his begins: the slowness of it is 1 up to the first, none at the second.
inline constexpr uint64_t kGiftsReaction = 0x14;
inline float Slowness(float ability) {
  constexpr float kQuickFrom = 40.0f, kQuickFull = 99.0f, kQuickSpan = -59.0f;
  return ability <= kQuickFrom ? 1.0f : ability >= kQuickFull ? 0.0f : (ability - kQuickFull) / kQuickSpan;
}

// The analysis' measure of a man (0x140A714A0, 0x140A714E0, 0x140A71500 each give one): entries in order of rank, eleven a side, then each man's rank.
inline constexpr uint64_t kRanksOfMen = 0xB2;
struct Ranked {
  uint32_t player;
  float value;
};
inline float MeasureOf(uint64_t measures, uint32_t player) {
  if (player >= 22) return 0.0f;
  return At<Ranked>(measures + sizeof(Ranked) * (At<uint8_t>(measures + kRanksOfMen + player) + (player >= 11 ? 11 : 0))).value;
}

// What goes with a run's worth into the run's record of the man: its kind, two words, and eight flags (OPEN what each says; the movement reads them).
struct Record {
  int32_t kind, unknown_04, unknown_08, unknown_0C;
  uint8_t flags[8];
  uint64_t unknown_18;
};
inline constexpr uint64_t kRecordBytes = 0x20;
static_assert(sizeof(Record) == kRecordBytes);

// What the manager hands a kind of run.
struct Context {
  uint64_t match_ai, team, registry;
  int32_t side;
  uint32_t reference;  // the man on the ball, or whom the team plays around
  uint8_t has_carrier;
  int32_t limit;       // of the run that is picking
  uint8_t unknown_28;
  uint64_t priorities, run_timers, pull_timers;
};
static_assert(offsetof(Context, side) == 0x18 && offsetof(Context, has_carrier) == 0x20 && offsetof(Context, limit) == 0x24 &&
              offsetof(Context, priorities) == 0x30 && offsetof(Context, pull_timers) == 0x40);

}  // namespace pes::runs
