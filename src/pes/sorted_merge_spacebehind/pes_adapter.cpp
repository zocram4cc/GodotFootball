// Two steps of sorting 24-byte entries: the merge from the back (0x14063B090) and the rotation (0x14063C160). See README.md.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"

void pes_fn_14063BF40(PesState& s);
void pes_fn_14063C4B0(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::sorted_merge::kNumbers;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kFrameBytes = 0x48, kDestinationEnd = 0x28, kBefore = 0x30, kSecondRunStays = 0x38;
constexpr uint64_t kKey = 0x8, kRest = 0xC;

// PES's own copy of an entry: the key and the rest are left alone where they would be copied onto themselves.
void Copy(uint64_t to, uint64_t from) {
  At<uint32_t>(to) = At<uint32_t>(from);
  At<uint32_t>(to + 4) = At<uint32_t>(from + 4);
  if (to + kKey != from + kKey) At<uint32_t>(to + kKey) = At<uint32_t>(from + kKey);
  if (to + kRest != from + kRest)
    for (uint64_t at = kRest; at < kNumbers.entry_bytes; at += 4) At<uint32_t>(to + at) = At<uint32_t>(from + at);
}

// (first run's begin and end, second run's begin and end, the destination's end, the order, a flag)
void MergeFromTheBack(PesState& s) {
  const uint64_t first = s.gpr[RCX], second = s.gpr[R8];
  uint64_t first_end = s.gpr[RDX], second_end = s.gpr[R9];
  uint64_t to = At<uint64_t>(s.gpr[RSP] + kDestinationEnd);
  const uint64_t before = At<uint64_t>(s.gpr[RSP] + kBefore);
  const uint8_t second_run_stays = At<uint8_t>(s.gpr[RSP] + kSecondRunStays);
  s.gpr[RSP] -= kFrameBytes;
  while (first_end != first && second_end != second) {
    const uint64_t a = first_end - kNumbers.entry_bytes, b = second_end - kNumbers.entry_bytes;
    // The order takes (the second run's entry, the first's).
    const bool second_is_before = CallFromPesFrame<bool>(s, pes_dispatch_lookup(At<uint64_t>(before)).fn, b, a);
    to -= kNumbers.entry_bytes;
    if (second_is_before) {
      Copy(to, a);
      first_end = a;
    } else {
      Copy(to, b);
      second_end = b;
    }
  }
  uint64_t answer = CallFromPesFrame<uint64_t>(s, pes_fn_14063BF40, second, second_end, to);
  if (second_run_stays == 0) answer = CallFromPesFrame<uint64_t>(s, pes_fn_14063BF40, first, first_end, answer);
  s.gpr[RSP] += kFrameBytes;
  s.gpr[RAX] = answer;
}

constexpr uint64_t kRotateFrameBytes = 0x28;

// The entries of [from, to) in the other order.
void Reverse(PesState& s, uint64_t from, uint64_t to) {
  while (from != to) {
    to -= kNumbers.entry_bytes;
    if (from == to) break;
    CallFromPesFrame(s, pes_fn_14063C4B0, from, to);  // swaps the two
    from += kNumbers.entry_bytes;
  }
}

// (begin, the entry that is to come first, end) -> where the old first entry now stands
void Rotate(PesState& s) {
  const uint64_t first = s.gpr[RCX], middle = s.gpr[RDX], end = s.gpr[R8];
  s.gpr[RSP] -= kRotateFrameBytes;
  Reverse(s, first, middle);
  Reverse(s, middle, end);
  Reverse(s, first, end);
  s.gpr[RSP] += kRotateFrameBytes;
  s.gpr[RAX] = first + uint64_t(int64_t(end - middle) / int64_t(kNumbers.entry_bytes)) * kNumbers.entry_bytes;
}

}  // namespace

PES_REPLACE_ANSWERS(14063B090, MergeFromTheBack, 8,
                    {s.rd(s.gpr[RSP] + kDestinationEnd, 8) - ((s.gpr[RDX] - s.gpr[RCX]) + (s.gpr[R9] - s.gpr[R8])),
                     (s.gpr[RDX] - s.gpr[RCX]) + (s.gpr[R9] - s.gpr[R8])})
PES_REPLACE_ANSWERS(14063C160, Rotate, 8, {s.gpr[RCX], s.gpr[R8] - s.gpr[RCX]})
