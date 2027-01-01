// A record of 24 bytes put at the end of the merge's side buffer. Past the buffer's noted end of use, that mark moves with it.
#pragma once
#include <cstdint>
#include <cstring>

namespace pes::lanes {

struct SideBuffer {  // as PES lays it out
  uint64_t begin, end, used;
};

inline void Append(SideBuffer& buffer, const uint8_t* record) {
  constexpr uint64_t kRecord = 24;
  const uint64_t at = buffer.end;
  if (at >= buffer.used) {
    if (at != 0) std::memmove(reinterpret_cast<void*>(at), record, kRecord);
    buffer.end += kRecord;
    buffer.used = buffer.end;
    return;
  }
  buffer.end = at + kRecord;
  std::memmove(reinterpret_cast<void*>(at), record, kRecord);
}

}  // namespace pes::lanes
