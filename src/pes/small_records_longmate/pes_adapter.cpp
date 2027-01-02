// Five small ones PES keeps side by side: 0x14063C950, 0x14063C990, 0x14063C9C0, 0x14063CCF0 and 0x14063CD70.
#include <bit>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "kinds.hpp"

void pes_fn_140A3D4F0(PesState& s);
void pes_fn_14063C410(PesState& s);

namespace {

using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kFrameLook = 0x28, kFrameFill = 0x38;
constexpr uint64_t kAskedWho = 0x08, kAskedWhich = 0x0C, kHolderEntry = 0x20, kEntryLast = 0x18;

// (what is asked, room for the answer): 0x140A3D4F0's answer for the two numbers of the record.
void AnswerForTheRecord(PesState& s) {
  const uint64_t asked = s.gpr[RCX], out = s.gpr[RDX], entry = s.gpr[RSP];
  s.gpr[RSP] = entry - kFrameLook;
  Call(s, pes_fn_140A3D4F0, out, At<uint32_t>(asked + kAskedWho), At<uint32_t>(asked + kAskedWhich));
  s.gpr[RSP] = entry, s.gpr[RAX] = out;
}

void Kind1Or18(PesState& s) { s.gpr[RAX] = pes::small_records::IsKind1Or18(int32_t(s.gpr[RCX])); }
void KindOfTheSet(PesState& s) { s.gpr[RAX] = pes::small_records::IsKindOfTheSet(int32_t(s.gpr[RCX])); }

// An entry of four numbers, filled by 0x14063C410 the first time it is asked for: its last number.
void TheEntrysLast(PesState& s) {
  const uint64_t holder = s.gpr[RCX], entry = s.gpr[RSP];
  const uint64_t kept = At<uint64_t>(holder + kHolderEntry);
  if (At<uint64_t>(kept) != 0 || At<int64_t>(kept + kEntryLast) <= 0) {
    s.gpr[RAX] = At<uint64_t>(kept + kEntryLast);
    return;
  }
  uint64_t fresh[2] = {};
  s.gpr[RSP] = entry - kFrameFill;
  pes::CallFromPesFrame(s, pes_fn_14063C410, reinterpret_cast<uint64_t>(fresh), At<uint64_t>(kept + kEntryLast));
  s.gpr[RSP] = entry;
  for (uint64_t at : {0, 8, 16}) s.wr(At<uint64_t>(holder + kHolderEntry) + at, fresh[0], 8);
  s.wr(At<uint64_t>(holder + kHolderEntry) + kEntryLast, fresh[1], 8);
  s.gpr[RAX] = At<uint64_t>(At<uint64_t>(holder + kHolderEntry) + kEntryLast);
}

// (a record, a number, a float in xmm2): both written into it.
void SetsTheTwo(PesState& s) {
  const uint64_t at = s.gpr[RCX];
  s.wr(at + 4, uint32_t(s.xmm[2][0]), 4);
  s.wr(at, uint32_t(s.gpr[RDX]), 4);
  s.gpr[RAX] = at;
}

}  // namespace

PES_REPLACE_ANSWERS(14063C950, AnswerForTheRecord, 8)
PES_REPLACE_ANSWERS(14063C990, Kind1Or18, 1)
PES_REPLACE_ANSWERS(14063C9C0, KindOfTheSet, 1)
PES_REPLACE_ANSWERS(14063CCF0, TheEntrysLast, 8)
PES_REPLACE_ANSWERS(14063CD70, SetsTheTwo, 8, {s.gpr[RCX], 8})
