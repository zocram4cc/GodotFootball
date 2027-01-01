// The goalkeeper's plan for a dive, as PES keeps it in his record from +0x12C8 (and builds it on its stack).
#pragma once
#include <cstddef>
#include <cstdint>

#include "../carrier_memory.hpp"

namespace pes::keeper_dive {

using carrier::Vec3;

struct Plan {
  uint8_t marked;        // the think's mark that he dives; not written by the planning
  uint8_t unknown_01[3];
  Vec3 ball_at;          // where the ball is when he takes it (INF)
  Vec3 where;            // where he goes for it
  float clip_time;       // when, in frames of 48 a second
  int32_t wait_ticks;    // INF
  Vec3 unknown_24;
  int32_t motion;        // OPEN: 67, 68 or 70
  uint8_t under_way;     // a dive is planned
  uint8_t kind;          // OPEN: 1, 2, 3 or 5
  uint8_t hold_ticks;    // after an event: ticks before the plan is made anew
  uint8_t unknown_37;    // OPEN: 1 when planned for a ball that gets round him, 0 when one passes him otherwise
  int32_t event_frame;   // of the ball's event the plan answers
};
static_assert(sizeof(Plan) == 0x3C && offsetof(Plan, where) == 0x10 && offsetof(Plan, motion) == 0x30 && offsetof(Plan, event_frame) == 0x38);

enum Kind : uint8_t { kKindOne = 1, kKindTwo = 2, kKindThree = 3, kKindFive = 5 };  // OPEN: what each does

}  // namespace pes::keeper_dive
