// The numbers of the five short functions (0x14050CD70, 0x14050D250, 0x140520350, 0x140520DE0, 0x1405293E0).
#pragma once

#include <cstdint>

namespace pes::short_answers {

struct Numbers {
  float hold_s = 0.8f, rounding = 0.5f;  // s a foul is held
  int one = 1, two = 2, three = 3;       // by the byte +0xA290
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::short_answers
