// Between PES's match and line.hpp. 0x140A77960: (grid, visitor, from, to).
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "line.hpp"

#define PES_FUNCTIONS(X) X(140A7C4F0) X(140A7C420)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum Register { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kBelow = 0x68;  // eight registers and 0x28 bytes

void CellsOfALine(PesState& s) {
  const uint64_t grid = s.gpr[RCX], visitor = s.gpr[RDX], from = s.gpr[R8], to = s.gpr[R9];
  s.gpr[RSP] -= kBelow;
  CallFromPesFrame(s, pes_fn_140A7C4F0, visitor);
  pes::grid_line::Walk(At<const pes::grid_line::Grid>(grid), At<float>(from), At<float>(from + 8), At<float>(to), At<float>(to + 8),
                       [&](int32_t cell) { CallFromPesFrame(s, pes_fn_140A7C420, visitor, cell); });
  s.gpr[RSP] += kBelow;
}

}  // namespace

PES_REPLACE(140A77960, CellsOfALine)
