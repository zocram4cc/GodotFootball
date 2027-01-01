// The numbers of "what does that man's touch add" (0x140A6DD30); PES's values.
#pragma once
#include <cstdint>

namespace pes::touch_worth {

struct Numbers {
  float own_side = -0.1f, still = 0.025f, moving = 0.05f;
  int motions_in_table = 94;
  uint32_t table_bits = 0x2C0, clip_bit = 1u << 16;  // OPEN
  float at_rest = 1e-4f;                             // the squared length under which the noted vector is nothing
};

}  // namespace pes::touch_worth
