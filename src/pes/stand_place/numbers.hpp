// The numbers of where a man stands (0x1409F5530), read from PES's program.
#pragma once
#include <cstdint>

namespace pes::stand_place {

struct Numbers {
  uint32_t scene_codes_ball = 17327268;  // a bit a code of 0x14234E8E0: codes in which the object places him (unless he holds the ball)
  uint32_t code_line = 18, code_named = 21;
  float short_of_line_m = 1.0f;          // code 18: the side that is not the second stands this short of the line (r14+0x18 +0x58)
  uint32_t dead_ball_kinds = 1108;       // a bit a value of match+0x1168 (2, 4, 6, 10)
  int32_t kind_cleared = 7;              // match+0x1554: with it the place is (0, 100)
  float cleared_z_m = 100.0f;
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::stand_place
