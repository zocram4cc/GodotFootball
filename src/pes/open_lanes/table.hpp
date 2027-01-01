// The table the man on the ball's brain reads of the ground ahead: which opponents stand before him, how far up each lane of a metre is free of
// their shadows, and the strips between them. PES's layout of it.
#pragma once
#include <cstddef>
#include <cstdint>

#include "../carrier_memory.hpp"

namespace pes::open_lanes {

using carrier::Vec3;

inline constexpr int kLanes = 71, kMarksMost = 11;

struct Mark {  // an opponent who casts a shadow of his own
  int32_t player;
  Vec3 at;
  float heading;
};
struct Strip {  // between two marks across the pitch
  int32_t nth, mark_before, mark_after;  // 255: the touchline
  float from_z, to_z;
  Vec3 widest_at;  // INF: what 0x1421396E0 picks in it
  float free_to;   // INF: from the deepest man to the lane's end there, along the attack
};
struct Table {
  int32_t lanes_filled;
  Vec3 lane[kLanes];  // where each lane stops being free
  int32_t marks;
  Mark mark[kMarksMost];
  int32_t strips;
  Strip strip[kMarksMost];  // PES writes a twelfth over what follows, should there be eleven marks
  Vec3 deepest;             // of the opponents
  Vec3 best_lane_end;
  float best_gap, direction;
};
static_assert(sizeof(Mark) == 20 && sizeof(Strip) == 36);
static_assert(offsetof(Table, marks) == 0x358 && offsetof(Table, mark) == 0x35C && offsetof(Table, strips) == 0x438 &&
              offsetof(Table, strip) == 0x43C && offsetof(Table, deepest) == 0x5C8 && offsetof(Table, best_lane_end) == 0x5D4 &&
              offsetof(Table, best_gap) == 0x5E0 && offsetof(Table, direction) == 0x5E4);

}  // namespace pes::open_lanes
