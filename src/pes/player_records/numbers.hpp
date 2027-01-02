#pragma once
#include <cstdint>

namespace pes::player_records {

struct Numbers {
  uint32_t records = 4389;  // in the table; a number beyond reads the one spare record
  // Four numbers of the table stand apart, each with its own kind (OPEN who they are).
  uint32_t special[4] = {2100, 2114, 2123, 2124};
  uint8_t special_kind[4] = {10, 12, 16, 8};
  uint32_t no_value = 256;
  uint32_t entries = 94, fallback_entry = 1;  // of the pointer table at +0x1528
};

}  // namespace pes::player_records
