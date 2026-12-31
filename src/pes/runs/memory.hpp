// PES's memory that the adapters of the runs share: what the manager (0x140525530) hands a kind of run, and where a team says what each man does.
#pragma once
#include <cstddef>
#include <cstdint>

namespace pes::runs {

inline constexpr uint64_t kTeamStates = 0xA2A0;  // what each man of the team is doing, by his number in it
inline constexpr uint64_t kSelectorAction = 0x11C;  // of a kind of run: the action it gives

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
