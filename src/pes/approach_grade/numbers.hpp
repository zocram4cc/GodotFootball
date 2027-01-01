#pragma once

#include <cstdint>

namespace pes::approach_grade {

struct Numbers {
  uint32_t forced_flag = 0x100, turned_flag = 0x8000, high_flags = 0x30, side_flag = 8;  // bits of the caller's flags: OPEN
  int forced = 8;
  int held_state = 5;                   // of the man at +0x5D0
  uint8_t held_kind = 3;                // of the thought's object at +0x1457: OPEN
  uint32_t last_player = 21;
  float full_circle = 360.f, half_circle = 180.f;
  float near_squared = 81.f;            // m2: an opponent within 9 m of the point
  float same_way = 40.f, facing_across = 90.f, turned_far = 165.f;  // degrees
  float close_squared = 7.83999968f;          // m2: 2.8 m
  float soon = 3.f;                     // of 0x14043B8B0: OPEN
  float alike = 90.f;                   // degrees between the two men's directions
  float mate_squared = 100.f;           // m2: 10 m
};

}  // namespace pes::approach_grade
