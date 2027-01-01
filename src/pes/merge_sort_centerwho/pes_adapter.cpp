// 0x140A78530: (first, last, count, buffer, order). The library's stable sort of eight-byte entries: runs of 32 sorted by insertion
// (0x140A79050), then merged into the buffer (0x140A78EE0) and back (0x140A78D80), the width doubling each way.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"

#define PES_FUNCTIONS(X) X(140A79050) X(140A78EE0) X(140A78D80)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum Register { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kBelow = 0x88;  // five registers and 0x60 bytes
constexpr uint64_t kTargetAt = 0x30, kBufferOf = 0x20, kOrderAt = 0x28;
constexpr int64_t kRun = 32;
constexpr uint64_t kRunBytes = kRun * 8;

void Sort(PesState& s) {
  uint64_t first = s.gpr[RCX];
  const uint64_t last = s.gpr[RDX], buffer = s.gpr[R9];
  const int64_t count = int64_t(s.gpr[R8]);
  const uint64_t order = s.rd(s.gpr[RSP] + kOrderAt, 8);
  s.gpr[RSP] -= kBelow;
  uint64_t run = first;
  for (int64_t i = count >= kRun ? count >> 5 : 0; i > 0; --i, run += kRunBytes)
    CallFromPesFrame(s, pes_fn_140A79050, run, run + kRunBytes, order);
  CallFromPesFrame(s, pes_fn_140A79050, run, last, order);
  for (int64_t width = kRun; width < count; width *= 2) {
    uint64_t room = At<uint64_t>(buffer + kBufferOf);
    At<uint64_t>(room + 8) = At<uint64_t>(room);
    const uint64_t target = s.gpr[RSP] + kTargetAt;
    for (uint64_t k = 0; k < 4; ++k) At<uint64_t>(target + 8 * k) = 0;
    At<uint64_t>(target + kBufferOf) = At<uint64_t>(buffer + kBufferOf);
    CallFromPesFrame(s, pes_fn_140A78EE0, first, last, target, width, count, order);
    width *= 2;
    room = At<uint64_t>(buffer + kBufferOf);
    CallFromPesFrame(s, pes_fn_140A78D80, At<uint64_t>(room), At<uint64_t>(room + 8), first, width, count, order);
  }
  s.gpr[RSP] += kBelow;
}

}  // namespace

PES_REPLACE(140A78530, Sort, {s.gpr[RCX], s.gpr[R8] * 8})
