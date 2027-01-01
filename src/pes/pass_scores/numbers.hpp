// The weights of a side's three scores a man (0x142137F90), each PES's own.
#pragma once

namespace pes::pass_scores {

struct Numbers {
  float first_weight = 0.2f;    // of 0x142138FF0
  float second_weight = 1.0f;   // of 0x142139410
  float third_weight = 1.0f;    // of 0x142139080
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::pass_scores
