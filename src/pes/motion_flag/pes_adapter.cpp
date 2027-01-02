// 0x1406B15E0(table, motion, nth) -> of the motion's nth listed entry (0x1406B1340 lists them), or with no list, bit 0 of the nth of its records
// (meaning OPEN).
#include "../pes_call.hpp"
#include "../pes_replace.hpp"

#define PES_FUNCTIONS(X) X(1406B1340) X(1403FB5B0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint32_t kOwnRecords = 0x1125, kMotionBytes = 0x390;
constexpr uint64_t kListedBytes = 20, kCount = 0x0B, kPointers = 0x1B8, kNothing = 0x1436F23D0;

void Reads(PesState& s) {
  const uint64_t table = s.gpr[RCX], given = s.gpr[R9];
  const uint32_t motion = uint32_t(s.gpr[RDX]), nth = uint32_t(s.gpr[R8]);
  s.gpr[RSP] -= 0x48;  // PES's stack at its calls
  const uint64_t list = s.gpr[RSP] + 0x28, tag = s.gpr[RSP] + 0x68;
  At<uint64_t>(s.gpr[RSP] + 0x20) = uint64_t(-2);
  pes::CallFromPesFrame(s, pes_fn_1406B1340, list, motion, nth, given);
  const uint64_t first = At<uint64_t>(list), end = At<uint64_t>(list + 8);
  uint32_t answer;
  if (int64_t(end - first) / int64_t(kListedBytes) != 0) {
    answer = At<uint32_t>(first + uint64_t(nth) * kListedBytes + 4);
  } else {
    const uint64_t record = motion < kOwnRecords ? uint64_t(motion) * kMotionBytes + At<uint64_t>(table) : At<uint64_t>(table + 8);
    uint64_t entry = 0;
    if (nth < At<uint8_t>(record + kCount)) entry = At<uint64_t>(record + uint64_t(nth) * 8 + kPointers);
    if (entry == 0) entry = kNothing;
    answer = At<uint8_t>(entry + 4) & 1;
  }
  if (first != 0) {
    At<uint32_t>(tag) = 2;
    CallFromPesFrame(s, pes_fn_1403FB5B0, tag, first);  // the heap
  }
  s.gpr[RSP] += 0x48;
  s.gpr[RAX] = answer;
}

}  // namespace

PES_REPLACE_ORDERS_ANSWERS(1406B15E0, Reads, 4, {s.gpr[RCX], 0x10})
