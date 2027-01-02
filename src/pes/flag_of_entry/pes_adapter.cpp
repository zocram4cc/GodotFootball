// PES's 0x1406B1930: (the tables, a record's number, an entry's place in it) -> bit 29 of the entry's first word.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"

namespace {

using pes::At;

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8 };
constexpr uint32_t kRecords = 4389, kFirstWithout = 0x834;
constexpr uint32_t kWithoutBits = 0x1804001;  // of the numbers from 0x834: 0, 14, 23 and 24 have no flag
constexpr uint64_t kRecordBytes = 912, kSpare = 0x08, kCount = 0x0C, kEntries = 0x208, kNoEntry = 0x1436F2510;

void FlagOfTheEntry(PesState& s) {
  const uint64_t tables = s.gpr[RCX];
  const uint32_t number = uint32_t(s.gpr[RDX]), place = uint32_t(s.gpr[R8]);
  const uint32_t from = number - kFirstWithout;
  if (from <= 24 && ((kWithoutBits >> from) & 1)) {
    s.gpr[RAX] = 0;
    return;
  }
  const uint64_t record = number < kRecords ? At<uint64_t>(tables) + number * kRecordBytes : At<uint64_t>(tables + kSpare);
  uint64_t entry = place < At<uint8_t>(record + kCount) ? At<uint64_t>(record + kEntries + uint64_t(place) * 8) : 0;
  if (entry == 0) entry = kNoEntry;
  s.gpr[RAX] = (At<uint32_t>(entry) >> 29) & 1;
}

}  // namespace

PES_REPLACE_ANSWERS(1406B1930, FlagOfTheEntry, 4)
