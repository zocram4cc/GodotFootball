#pragma once

#include <cstdint>

namespace pes::throw_in_mate {

struct Numbers {
  uint32_t note = 37;              // which of the thought's notes holds the nearest and farthest throw
  float behind_m = 5.f;            // m back from the thrower: such a mate has to be unmarked
  float marked_squared = 25.f;     // m^2: an opponent within 5 m marks him
  float room_m = 3.f, room_more_m = 5.f;  // m of lane asked for, growing with the throw's length
  float back_room = 1.3f;          // and so much more for a throw backwards
  float lane_angle = 220.f;        // degrees, what 0x14063DAB0 is asked with
  uint32_t quarter = 4;            // a quarter of a second of the opponents' running
};

}  // namespace pes::throw_in_mate
