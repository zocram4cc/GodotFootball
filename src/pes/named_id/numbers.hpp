// The numbers of 0x140A6A200: the id behind a name built from a record. Read from PES's program.
#pragma once
#include <cstdint>

namespace pes::named_id {

struct Numbers {
  int32_t none = 255;        // answered when no name comes out
  int32_t name_bytes = 32;
  int32_t own_counts = 2;    // counts below this have their value in the row of the man
  int32_t row_offset = 6;    // row = count + this, 11 a row
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::named_id
