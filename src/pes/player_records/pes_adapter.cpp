// Between PES and records.hpp.
#include "../marking/marking.hpp"
#include "../pes_replace.hpp"
#include "records.hpp"

#define PES_FUNCTIONS(X) X(1403FB410)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using namespace pes::player_records;
using pes::At;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kDefaultOther = 0x1436F2510, kDefaultPart = 0x1436F23F0, kSingleton = 0x1436F2648, kEntries = 0x1528;

const Record& RecordOf(PesState& s) { return Of(At<const Table>(s.gpr[RCX]), uint32_t(s.gpr[RDX]), Numbers{}); }

// (table, number) -> the record's byte at +0xC, 1 for the special numbers
void CountOfOthers(PesState& s) {
  s.gpr[RAX] = Special(uint32_t(s.gpr[RDX]), Numbers{}) >= 0 ? 1 : RecordOf(s).other_count;
}
// (table, number, which) -> the kind
void KindOf(PesState& s) {
  const int special = Special(uint32_t(s.gpr[RDX]), Numbers{});
  if (special >= 0) {
    s.gpr[RAX] = Numbers{}.special_kind[special];
    return;
  }
  const Record& record = RecordOf(s);
  const uint32_t which = uint32_t(s.gpr[R8]);
  uint64_t other = which < record.other_count ? reinterpret_cast<const uint64_t*>(record.others)[which] : 0;
  if (other == 0) other = kDefaultOther;
  s.gpr[RAX] = At<uint8_t>(other + 3) & 31;
}
uint32_t PartFlags(PesState& s) {
  const Record& record = RecordOf(s);
  const uint32_t which = uint32_t(s.gpr[R8]);
  uint64_t part = which < record.part_count ? reinterpret_cast<const uint64_t*>(record.parts)[which] : 0;
  if (part == 0) part = kDefaultPart;
  return At<uint32_t>(part);
}
// bit 12: 0 where set, -1 where not
void Bit12(PesState& s) { s.gpr[RAX] = uint64_t(int64_t(int8_t(((PartFlags(s) >> 12) & 1) - 1))); }
void Bit15(PesState& s) { s.gpr[RAX] = (PartFlags(s) >> 15) & 1; }
void Bit13(PesState& s) { s.gpr[RAX] = (PartFlags(s) >> 13) & 1; }
// (table, number) -> 9 bits of the number's four bytes in the second table
void ValueOf(PesState& s) {
  const uint32_t number = uint32_t(s.gpr[RDX]);
  const uint64_t values = number < Numbers{}.records ? At<uint64_t>(s.gpr[RCX] + 8) : 0;
  s.gpr[RAX] = values == 0 ? Numbers{}.no_value : At<uint16_t>(values + 4 * uint64_t(number)) & 511u;
}
// () -> the object, made the first time
void Singleton(PesState& s) {
  constexpr uint64_t kBelow = 0x28;
  uint64_t object = At<uint64_t>(kSingleton);
  if (object == 0) {
    s.gpr[RSP] -= kBelow;
    const uint64_t size_at = s.gpr[RSP] + 0x30;
    s.wr(size_at, 13, 4);
    object = pes::CallFromPesFrame<uint64_t>(s, pes_fn_1403FB410, size_at, object + 0x10, 0);
    s.gpr[RSP] += kBelow;
    if (object != 0) {
      At<uint8_t>(object) = 0;
      At<uint64_t>(object + 8) = 0;
    }
    At<uint64_t>(kSingleton) = object;
  }
  s.gpr[RAX] = object;
}
// (object, index) -> the entry, the second where there is none
void Entry(PesState& s) {
  const int32_t index = int32_t(s.gpr[RDX]);
  uint64_t entry = index < int32_t(Numbers{}.entries) ? At<uint64_t>(s.gpr[RCX] + kEntries + 8 * int64_t(index)) : 0;
  if (entry == 0) entry = At<uint64_t>(s.gpr[RCX] + kEntries + 8 * Numbers{}.fallback_entry);
  s.gpr[RAX] = entry;
}

}  // namespace

PES_REPLACE_ANSWERS(1406B17A0, CountOfOthers, 1)
PES_REPLACE_ANSWERS(1406B1B50, KindOf, 1)
PES_REPLACE_ANSWERS(1406B1BD0, Bit12, 4)
PES_REPLACE_ANSWERS(1406B1C20, Bit15, 1)
PES_REPLACE_ANSWERS(1406B2030, Bit13, 1)
PES_REPLACE_ANSWERS(1406B4E70, ValueOf, 4)
PES_REPLACE_ANSWERS(1406B4EA0, Singleton, 8, {0x1436F2648, 8})
PES_REPLACE_ANSWERS(1406D9010, Entry, 8)
