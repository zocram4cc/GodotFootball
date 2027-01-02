// The table of 20 rows by 72 directions that 0x14063DA00 reads (asked by 0x14063D3C0).
#pragma once

namespace pes::angle_entry {

struct Numbers {
  int rows = 20;               // a row outside them is the first
  int directions = 72;         // of 5 degrees
  int hundredths = 500;        // each; up to half of one further is still the lower
};
inline constexpr Numbers kPes{};

}  // namespace pes::angle_entry
