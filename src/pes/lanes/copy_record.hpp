// The copy of a record of 87 bytes, field by field as its type has them; the gaps between the fields are left as they were. OPEN what it holds.
#pragma once
#include <cstdint>
#include <cstring>

namespace pes::lanes {

inline void CopyRecord(uint8_t* to, const uint8_t* from) {
  struct Field {
    uint8_t at, bytes;
  };
  static constexpr Field kFields[] = {{0x00, 1},  {0x04, 4},  {0x08, 4},  {0x0C, 12}, {0x18, 4},  {0x1C, 8},  {0x24, 12}, {0x30, 4},
                                      {0x34, 4},  {0x38, 1},  {0x39, 1},  {0x3A, 1},  {0x3B, 1},  {0x3C, 1},  {0x40, 4},  {0x44, 4},
                                      {0x48, 1},  {0x49, 1},  {0x4C, 4},  {0x50, 4},  {0x54, 1},  {0x55, 1},  {0x56, 1}};
  for (const Field& field : kFields) std::memmove(to + field.at, from + field.at, field.bytes);
}

}  // namespace pes::lanes
