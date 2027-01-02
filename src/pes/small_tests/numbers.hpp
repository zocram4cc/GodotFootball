// The numbers of five short functions (0x140508280 and after), read from PES's program.
#pragma once
#include <cstdint>

namespace pes::small_tests {

struct Numbers {
  float long_s = 1.1f;            // 0x140508280: this many seconds, in ticks
  float short_of_second = 6.0f;   // 0x1405082A0: a sixth of a second, less one tick
  uint32_t kind_with_flag = 5;    // 0x140509E10: only this kind
  int flag_bit = 12;              // of its word at +0x38
  uint32_t first_code = 67;       // 0x140509F10: codes 67 to 75 without 69 and 73
  uint32_t codes = 0b110111011;   // a bit a code from the first
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::small_tests
