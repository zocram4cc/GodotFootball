// PES's container of records of 24 bytes: copies, a pass over each, and the room for a temporary one (0x14063BF40, 0x14063BFD0, 0x14063C060,
// 0x14063C0F0, 0x14063C410). The copies here; the others are only calls of PES's.
#pragma once
#include <cstdint>
#include <cstring>

namespace pes::record_list {

struct Record {
  uint32_t key, second, third;
  uint32_t at[3];
};
static_assert(sizeof(Record) == 24);

// One over another, leaving alone what already is its own source, as PES copies them.
inline void Copy(Record& to, const Record& from) {
  to.key = from.key;
  to.second = from.second;
  if (&to != &from) {
    to.third = from.third;
    std::memcpy(to.at, from.at, sizeof to.at);
  }
}

inline Record* CopyForward(const Record* first, const Record* last, Record* to) {
  for (; first != last; ++first, ++to) Copy(*to, *first);
  return to;
}

inline Record* CopyBackward(const Record* first, const Record* last, Record* end) {
  while (last != first) Copy(*--end, *--last);
  return end;
}

}  // namespace pes::record_list
