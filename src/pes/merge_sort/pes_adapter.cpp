// Between PES's memory and rules.hpp: 0x14063B1F0, asked by 0x14063C250.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X) X(14063BD70) X(14063BC10) X(14063BAD0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::AddressOf;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kBuffer = 0x20;  // of the holder: two pointers to the buffer's begin and end

// (first, last, count, holder, order)
void Run(PesState& s) {
  constexpr uint64_t kBelow = 0x88;  // five registers and 0x60 bytes
  const uint64_t first = s.gpr[RCX], last = s.gpr[RDX], holder = s.gpr[R9];
  const int64_t count = int64_t(s.gpr[R8]);
  const uint64_t order = s.rd(s.gpr[RSP] + 0x28, 8);
  s.gpr[RSP] -= kBelow;
  pes::merge_sort::Sort(
      first, last, count, [&](uint64_t from, uint64_t to) { CallFromPesFrame(s, pes_fn_14063BD70, from, to, order); },
      [&](int64_t width) {
        const uint64_t buffer = At<uint64_t>(holder + kBuffer);
        At<uint64_t>(buffer + 8) = At<uint64_t>(buffer);
        uint64_t into[5] = {0, 0, 0, 0, At<uint64_t>(holder + kBuffer)};
        CallFromPesFrame(s, pes_fn_14063BC10, first, last, AddressOf(into), width, count, order);
      },
      [&](int64_t width) {
        const uint64_t buffer = At<uint64_t>(holder + kBuffer);
        CallFromPesFrame(s, pes_fn_14063BAD0, At<uint64_t>(buffer), At<uint64_t>(buffer + 8), first, width, count, order);
      });
  s.gpr[RSP] += kBelow;
}

}  // namespace

PES_REPLACE(14063B1F0, Run)
