// PES 0x140A74F00 (asked by 0x1405AABA0) empties a record of three lists of twenty. Byte by byte as PES writes it: the gaps it leaves
// keep what they held. What the record keeps is OPEN.
#pragma once

#include <cstdint>
#include <cstring>

#include "numbers.hpp"

namespace pes::chance_record {

inline void Zero(uint8_t* at, int bytes) { std::memset(at, 0, bytes); }
inline void Put(uint8_t* at, uint32_t v) { std::memcpy(at, &v, 4); }
inline void Put(uint8_t* at, float v) { std::memcpy(at, &v, 4); }

inline void Clear(uint8_t* r) {
  Zero(r, 5);
  Zero(r + 0x08, 0x10);
  Zero(r + 0x18, Numbers::kEntries * 12);
  Zero(r + 0x108, 0x15);
  for (int k = 0; k < Numbers::kEntries; ++k) {
    uint8_t* e = r + 0x120 + k * 0x24;
    Zero(e, 0x1C);
    Put(e + 0x1C, kNumbers.no_value);
    Zero(e + 0x20, 1);
  }
  Zero(r + 0x3F0, 8);
  for (int k = 0; k < Numbers::kEntries; ++k) {
    uint8_t* e = r + 0x3F8 + k * 16;
    Zero(e, 8);
    Put(e + 8, uint32_t(1));
    Zero(e + 12, 1);
  }
  Zero(r + 0x538, 0x1C);
  Put(r + 0x54C, kNumbers.no_value);
}

}  // namespace pes::chance_record
