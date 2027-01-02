#pragma once

#include <cstdint>

namespace pes::number_by_kind {

struct Numbers {
  int apart = 3, apart_answer = 18;  // this of 0x140A81230's answers has a number of its own
};

// PES's table is read from the program: four stretches of 16 bytes, then two words, 8 bytes a row. OPEN what the numbers name.
inline constexpr uint64_t kStretches[4] = {0x1425C5650, 0x1425C5670, 0x1425C5680, 0x1425C5660};
inline constexpr int32_t kLastRow[2] = {10, 11};

}  // namespace pes::number_by_kind
