// The merge of two sorted runs of 24-byte entries, from the back (0x14063B090). See README.md.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"

void pes_fn_14063BF40(PesState& s);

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

}  // namespace

PES_REPLACE_ORDERS(14063B090, MergeFromTheBack)
