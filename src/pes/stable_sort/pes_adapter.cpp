// (first, last, count, spare room, order): the call of 0x140A79240. `last` is used as PES hands it.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "stable_sort.hpp"

#define PES_FUNCTIONS(X) X(140A79050) X(140A79B90) X(140A78530) X(140A788C0) X(140A79240)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x80, kFifthArgument = 0x28, kEntryBytes = 8;

struct Steps {
  PesState& s;
  const uint64_t first, last, room, order;
  const int64_t count;

  void ByInsertion() { CallFromPesFrame<void>(s, pes_fn_140A79050, first, last, order); }
  int64_t Room() { return CallFromPesFrame<int64_t>(s, pes_fn_140A79B90, room); }
  uint64_t At_(int64_t n) const { return first + uint64_t(n) * kEntryBytes; }
  uint64_t End(int64_t from, int64_t n) const { return from + n == count ? last : At_(from + n); }
  void ThroughTheRoom(int64_t from, int64_t n) { CallFromPesFrame<void>(s, pes_fn_140A78530, At_(from), End(from, n), n, room, order); }
  void ByHalves(int64_t from, int64_t n) { CallFromPesFrame<void>(s, pes_fn_140A79240, At_(from), End(from, n), n, room, order); }
  void Merge(int64_t half, int64_t rest) { CallFromPesFrame<void>(s, pes_fn_140A788C0, first, At_(half), last, half, rest, room, order); }
};

void StableSort(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Steps steps{s, s.gpr[RCX], s.gpr[RDX], s.gpr[R9], At<uint64_t>(entry + kFifthArgument), int64_t(s.gpr[R8])};
  s.gpr[RSP] = entry - kFrame;
  pes::stable_sort::Sort(steps, steps.count);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ANSWERS(140A79240, StableSort, 0)
