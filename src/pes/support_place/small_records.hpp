// A small record PES sets up and asks about (0x14063A290 and its neighbours): zeroed, with two times at -1. What it records is OPEN.
#pragma once
#include <cstdint>
#include <cstring>

namespace pes::support_place {

inline constexpr float kNoTime = -1.0f;

inline void ClearRecord(unsigned char* record) {
  std::memset(record, 0, 0x50 + 1);  // 0x51 to 0x53 are left as they are
  std::memset(record + 0x54, 0, 0x20);
  std::memcpy(record + 0x18, &kNoTime, sizeof kNoTime);
  std::memcpy(record + 0x4C, &kNoTime, sizeof kNoTime);
}

}  // namespace pes::support_place
