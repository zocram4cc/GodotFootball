// A step of the C++ library's stable sort as PES has it for one list (0x14063C250): halves sorted, then merged. No rule of
// football in it. (first, last, how many, the order, buffer)
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"

void pes_fn_14063BD70(PesState& s);
void pes_fn_14063CCF0(PesState& s);
void pes_fn_14063B1F0(PesState& s);
void pes_fn_14063C250(PesState& s);
void pes_fn_14063B5D0(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x58;

void SortAStretch(PesState& s) {
  const pes::sorted_merge::Numbers n;
  const uint64_t entry = s.gpr[RSP], first = s.gpr[RCX], last = s.gpr[RDX], order = s.gpr[R9];
  const int64_t count = int64_t(s.gpr[R8]);
  const uint64_t buffer = At<uint64_t>(entry + 0x28);
  if (count <= n.by_insertion) {  // PES jumps there from the caller's stack
    pes::StackRoom(s, 0).JumpTo(pes_fn_14063BD70, first, last, buffer, order);
    return;
  }
  s.gpr[RSP] = entry - kFrame;
  const int64_t half = (count + 1) / 2, rest = count - half;
  const uint64_t middle = first + uint64_t(half) * n.entry_bytes;
  const bool fits = !(half > CallFromPesFrame<int64_t>(s, pes_fn_14063CCF0, order));
  void (*const sort)(PesState&) = fits ? pes_fn_14063B1F0 : pes_fn_14063C250;
  CallFromPesFrame(s, sort, first, middle, half, order, buffer);
  CallFromPesFrame(s, sort, middle, last, rest, order, buffer);
  CallFromPesFrame(s, pes_fn_14063B5D0, first, middle, last, half, rest, order, buffer);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ORDERS(14063C250, SortAStretch)
