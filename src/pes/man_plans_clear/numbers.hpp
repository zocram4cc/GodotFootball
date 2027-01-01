// The values an empty record starts with. PES's own.
#pragma once
#include <cstdint>

namespace pes::man_plans_clear {

struct Numbers {
  uint32_t kind = 6;                  // OPEN what the two words are
  uint64_t kind_wide = 6;
  uint64_t nobody = 0xFF;             // an entry of a list with no man
  uint8_t unranked = 0x0A;            // a man's rank in an empty list
};

}  // namespace pes::man_plans_clear
