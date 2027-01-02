// A man's entry of one side's table (0x140A3B2A0), read from PES's memory. See README.md.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "numbers.hpp"

namespace {

using pes::At;
using pes::man_entry::kNumbers;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8 };

constexpr uint64_t kTableSide = 0x0, kTableEntryOfSlot = 0x4, kEntryValue = 0xD8;
constexpr uint64_t kNobody = 0x14351AE30;  // in PES's program: what a number past the 22nd gets

// (the table, where to put it, the man) -> where it was put
void EntryOfTheMan(PesState& s) {
  const uint64_t table = s.gpr[RCX], out = s.gpr[RDX];
  const uint32_t player = uint32_t(s.gpr[R8]);
  s.gpr[RAX] = out;
  if (player >= uint32_t(kPlayers)) {
    At<uint64_t>(out) = At<uint64_t>(kNobody);
    return;
  }
  uint64_t entry = table;
  // A man of the other side than the table.s gets the first entry.
  if (At<uint32_t>(table + kTableSide) == uint32_t(player >= uint32_t(kTeamSize))) {
    const uint32_t which = At<uint32_t>(table + kTableEntryOfSlot + 4 * (player % kTeamSize));
    if (which < kNumbers.entries) entry += which * kNumbers.entry_bytes;
  }
  At<uint64_t>(out) = At<uint64_t>(entry + kEntryValue);
}

}  // namespace

PES_REPLACE_ANSWERS(140A3B2A0, EntryOfTheMan, 8, {s.gpr[RDX], sizeof(uint64_t)})
