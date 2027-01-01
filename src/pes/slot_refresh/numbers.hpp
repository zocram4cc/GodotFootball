// The numbers of 0x142110370.
#pragma once

namespace pes::slot_refresh {

struct Numbers {
  int slots = 25;  // the most, and the number that ends the list
  int first_switch = 3, second_switch = 4;  // of the object's set at +0x14 (0x142117350)
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::slot_refresh
