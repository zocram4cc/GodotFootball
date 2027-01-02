// The table of receivers as PES lays it out, and the rules that need only their inputs.
#pragma once
#include <cstddef>
#include <cstdint>

#include "../team_shape.hpp"
#include "numbers.hpp"

namespace pes::receiver_room {

struct Opponent {
  uint8_t there;
  uint8_t unknown_01[3];
  pes::shape::Vec3 at;  // where he will be
  float away_m, bearing;
  uint32_t lead;  // ticks he was carried on by
};
struct Receiver {
  uint8_t there;
  uint8_t unknown_01[3];
  pes::shape::Vec3 at;
  int32_t room;  // 0 somebody within the first ring, 1 within the second, 2 within the third, 3 nobody
  float ring_m[3];
  // How many calls in a row the room has been: 0; 0 or 1; 0, 1 or 2; 3.
  uint32_t calls_0, calls_to_1, calls_to_2, calls_3;
  uint32_t within[3];  // opponents within each ring
  Opponent opponents[11];
};
static_assert(sizeof(Opponent) == 0x1C && sizeof(Receiver) == 0x170 && offsetof(Receiver, room) == 0x10 && offsetof(Receiver, calls_0) == 0x20 &&
              offsetof(Receiver, opponents) == 0x3C);

// 1 where `depth` is not past `full`, 0 where it is not short of `none`.
inline float Ramp(float depth, float full, float none) {
  if (!(full < depth)) return 1.0f;
  if (!(depth < none)) return 0.0f;
  return (depth - none) / (full - none);
}

inline float CarriedOn(float away_m) {
  if (!(kNumbers.close_none_m < away_m)) return 0.0f;
  if (!(away_m < kNumbers.close_all_m)) return 1.0f;
  return (away_m - kNumbers.close_none_m) / 3.0f;
}

inline int32_t Room(const uint32_t (&within)[3]) { return within[0] >= 1 ? 0 : within[1] >= 1 ? 1 : within[2] >= 1 ? 2 : 3; }

// The man on the ball is hemmed in sooner: by two within the second ring, or three within the third.
inline int32_t Hemmed(int32_t room, const uint32_t (&within)[3]) {
  if (within[1] >= 2) return room >= 1 ? 0 : room;
  if (within[2] >= 3 && room >= 2) return 1;
  return room;
}

inline void Count(Receiver& r) {
  if (r.room == 0) ++r.calls_0, ++r.calls_to_1, ++r.calls_to_2, r.calls_3 = 0;
  else if (r.room == 1) r.calls_0 = 0, ++r.calls_to_1, ++r.calls_to_2, r.calls_3 = 0;
  else {
    r.calls_0 = 0, r.calls_to_1 = 0;
    if (r.room == 2) ++r.calls_to_2, r.calls_3 = 0;
    else ++r.calls_3, r.calls_to_2 = 0;
  }
}

}  // namespace pes::receiver_room
