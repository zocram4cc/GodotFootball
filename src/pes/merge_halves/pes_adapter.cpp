// PES 0x14063B920 (asked by 0x14063B5D0): the merge of two sorted runs of 24-byte entries that lie one behind the other, with a buffer when the
// shorter run fits it, else by rotating. INF: this is the C++ library's merge of a stable sort; only its choice of way is written here, the
// moves are PES's.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"

#define PES_FUNCTIONS(X) X(14063CCF0) X(14063C160) X(14063C0F0) X(140227930) X(14063BF40) X(14063C060)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kEntryBytes = 24, kBufferVector = 0x20;

// (first, mid, last, entries of the first run, of the second, buffer) -> as PES's
void Merge(PesState& s) {
  constexpr uint64_t kBelow = 0x88;  // three registers and 112 bytes
  const uint64_t first = s.gpr[RCX], mid = s.gpr[RDX], last = s.gpr[R8];
  const int64_t left = int64_t(s.gpr[R9]);
  const int64_t right = int64_t(s.rd(s.gpr[RSP] + 0x28, 8));
  const uint64_t buffer = s.rd(s.gpr[RSP] + 0x30, 8);
  if (left == 0 || right == 0) {
    s.gpr[RAX] = first + uint64_t(right) * kEntryBytes;
    return;
  }
  s.gpr[RSP] -= kBelow;
  const auto room = [&] { return CallFromPesFrame<int64_t>(s, pes_fn_14063CCF0, buffer); };

  // Lays the run [from, to) into the buffer. The four halves of PES's record are kept as it keeps them.
  const auto put_aside = [&](uint64_t from, uint64_t to) {
    alignas(16) uint64_t frame[10] = {};  // PES writes 40 bytes from +0x28
    const uint64_t at = reinterpret_cast<uint64_t>(frame);
    const uint64_t vector = At<uint64_t>(buffer + kBufferVector);
    At<uint64_t>(vector + 8) = At<uint64_t>(vector);
    frame[4] = At<uint64_t>(buffer + kBufferVector);
    CallFromPesFrame(s, pes_fn_14063C0F0, at + 0x28, from, to, at);
    if (frame[5] != 0) CallFromPesFrame(s, pes_fn_140227930, frame[5]);
  };
  const auto held = [&](int k) { return At<uint64_t>(At<uint64_t>(buffer + kBufferVector) + k * 8); };

  int64_t way;  // 0 rotate, 1 the second run aside, 2 the first
  if (left > right) {
    way = right > room() ? 0 : 1;
  } else if (left > room()) {
    way = right > room() ? 0 : 1;
  } else {
    way = 2;
  }

  uint64_t answer;
  if (way == 0) {
    if (first == mid)
      answer = last;
    else if (mid == last)
      answer = first;
    else
      answer = CallFromPesFrame<uint64_t>(s, pes_fn_14063C160, first, mid, last, 0);
  } else if (way == 1) {
    put_aside(mid, last);
    CallFromPesFrame(s, pes_fn_14063BF40, first, mid, last);
    const uint64_t begin = held(0), end = held(1);
    answer = CallFromPesFrame<uint64_t>(s, pes_fn_14063C060, begin, end, first);
  } else {
    put_aside(first, mid);
    CallFromPesFrame(s, pes_fn_14063C060, mid, last, first);
    const uint64_t begin = held(0), end = held(1);
    answer = CallFromPesFrame<uint64_t>(s, pes_fn_14063BF40, begin, end, last);
  }
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = answer;
}

}  // namespace

PES_REPLACE_ANSWERS(14063B920, Merge, 8, {s.gpr[RCX], s.gpr[R8] - s.gpr[RCX]})
