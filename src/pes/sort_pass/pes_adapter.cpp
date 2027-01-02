// 0x140A78EE0(first, last, out, chunk, count, order): one pass of the merge sort of PES's C++ library (asked by 0x140A78530). It merges the sorted runs of
// `chunk` entries of 8 bytes two by two into out. Nothing about the players is decided here.
#include "../pes_call.hpp"
#include "../pes_replace.hpp"

#define PES_FUNCTIONS(X) X(140A78700) X(140227930) X(1408C8220)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kIteratorAt = 0x20, kEntry = 8;  // an output iterator: 0x20 bytes its ownership, then where it writes

void Pass(PesState& s, uint64_t first, uint64_t last, uint64_t out, int64_t chunk, int64_t count, uint64_t order) {
  const uint64_t base = s.gpr[RSP];  // PES's stack at its calls
  const uint64_t into = base + 0x40, given_back = base + 0x68;
  const auto fresh = [&] {  // an iterator that owns nothing, at out's place
    const uint64_t at = At<uint64_t>(out + kIteratorAt);
    for (uint64_t word = 0; word < 4; ++word) At<uint64_t>(into + word * 8) = 0;
    At<uint64_t>(into + kIteratorAt) = at;
  };
  const auto release = [&](uint64_t holder) {
    const uint64_t owned = At<uint64_t>(holder);
    if (owned != 0) CallFromPesFrame(s, pes_fn_140227930, owned);
  };
  const int64_t run = chunk * 2;
  for (; count >= run; count -= run) {
    const uint64_t middle = first + uint64_t(chunk) * kEntry, end = middle + uint64_t(chunk) * kEntry;
    fresh();
    const uint64_t came = CallFromPesFrame<uint64_t>(s, pes_fn_140A78700, given_back, first, middle, middle, end, into, order, 0);
    At<uint64_t>(out + kIteratorAt) = At<uint64_t>(came + kIteratorAt);
    release(given_back);
    first = end;
  }
  fresh();
  if (count <= chunk) {  // one run is left: it is copied
    CallFromPesFrame(s, pes_fn_1408C8220, given_back, first, last, into);
  } else {
    const uint64_t middle = first + uint64_t(chunk) * kEntry;
    CallFromPesFrame(s, pes_fn_140A78700, given_back, first, middle, middle, last, into, order, 0);
  }
  release(given_back);
  release(out);
}

void PassesOnce(PesState& s) {
  const uint64_t first = s.gpr[RCX], last = s.gpr[RDX], out = s.gpr[R8];
  const int64_t chunk = int64_t(s.gpr[R9]), count = int64_t(At<uint64_t>(s.gpr[RSP] + 0x28));
  const uint64_t order = At<uint64_t>(s.gpr[RSP] + 0x30);
  s.gpr[RSP] -= 0xB8;
  Pass(s, first, last, out, chunk, count, order);
  s.gpr[RSP] += 0xB8;
}

}  // namespace

PES_REPLACE_ORDERS(140A78EE0, PassesOnce, {s.gpr[R8], 0x28})
