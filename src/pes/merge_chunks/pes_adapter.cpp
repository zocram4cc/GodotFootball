// One pass of a merge sort over entries of 24 bytes (0x14063BC10, asked by 0x14063B1F0): neighbouring runs of `run` entries are merged by
// 0x14063B450. The predicate is an object of 0x28 bytes handed by value, held by count at +0. UNPROVEN.
#include <cstring>

#include "../pes_replace.hpp"
#include "../pes_call.hpp"

#define PES_FUNCTIONS(X) X(14063B450) X(14063C0F0) X(140227930)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr int64_t kEntry = 24;

void Release(PesState& s, uint64_t held) {
  if (held != 0) pes::CallFromPesFrame(s, pes_fn_140227930, held);
}

void Pass(PesState& s, uint64_t frame, uint64_t first, uint64_t last, uint64_t predicate, int64_t run, int64_t left, uint64_t buffer) {
  const uint64_t out = frame - 0x19, copy = frame - 0x41, count_of_copy = frame - 0x21;  // PES's places on its stack
  const auto copy_predicate = [&] {
    std::memset(&At<uint8_t>(copy), 0, 0x20);
  };
  At<uint64_t>(frame - 0x49) = uint64_t(-2);
  const int64_t two = run * 2;
  for (; two <= left; left -= two) {
    const uint64_t middle = first + uint64_t(run * kEntry), end = middle + uint64_t(run * kEntry);
    copy_predicate();
    At<uint64_t>(count_of_copy) = At<uint64_t>(predicate + 0x20);
    const uint64_t result = pes::CallFromPesFrame<uint64_t>(s, pes_fn_14063B450, out, first, middle, middle, end, copy, buffer, uint8_t(0));
    At<uint64_t>(predicate + 0x20) = At<uint64_t>(result + 0x20);
    Release(s, At<uint64_t>(out));
    first = end;
  }
  copy_predicate();
  if (left > run) {
    const uint64_t middle = first + uint64_t(run * kEntry);
    At<uint64_t>(count_of_copy) = At<uint64_t>(predicate + 0x20);
    pes::CallFromPesFrame(s, pes_fn_14063B450, out, first, middle, middle, last, copy, buffer, uint8_t(0));
  } else {
    At<uint64_t>(count_of_copy) = At<uint64_t>(predicate + 0x20);
    pes::CallFromPesFrame(s, pes_fn_14063C0F0, out, first, last, copy);
  }
  Release(s, At<uint64_t>(out));
  Release(s, At<uint64_t>(predicate));
}

// (first, last, predicate, run, count, buffer)
void MergeChunks(PesState& s) {
  constexpr uint64_t kBelow = 0xD8, kFrameBelow = 0x4F;  // seven registers and 0xA0 bytes; PES's rbp
  const uint64_t first = s.gpr[RCX], last = s.gpr[RDX], predicate = s.gpr[R8];
  const int64_t run = int64_t(s.gpr[R9]), count = int64_t(s.rd(s.gpr[RSP] + 0x28, 8));
  const uint64_t buffer = s.rd(s.gpr[RSP] + 0x30, 8);
  const uint64_t frame = s.gpr[RSP] - kFrameBelow;
  s.gpr[RSP] -= kBelow;
  Pass(s, frame, first, last, predicate, run, count, buffer);
  s.gpr[RSP] += kBelow;
}

// (first, last, first2, last2, dest end, ?, keep): merges two sorted runs of {4 bytes, float} from the back, highest float last; of equals the
// second run's goes further back. With `keep` set, what is left of the first run is not moved (0x140A78480).
void MergeBack(PesState& s) {
  const uint64_t first = s.gpr[RCX], first2 = s.gpr[R8];
  uint64_t last = s.gpr[RDX], last2 = s.gpr[R9];
  uint64_t to = s.rd(s.gpr[RSP] + 0x28, 8);
  const bool keep = uint8_t(s.rd(s.gpr[RSP] + 0x38, 1)) != 0;
  if (first != last && first2 != last2) {
    for (;;) {
      to -= 8;
      if (At<float>(last - 4) > At<float>(last2 - 4)) {
        last -= 8;
        At<uint64_t>(to) = At<uint64_t>(last);
        if (last == first) break;
      } else {
        last2 -= 8;
        At<uint64_t>(to) = At<uint64_t>(last2);
        if (last2 == first2) break;
      }
    }
  }
  to -= last2 - first2;
  std::memmove(reinterpret_cast<void*>(to), reinterpret_cast<const void*>(first2), last2 - first2);
  if (!keep) {
    to -= last - first;
    std::memmove(reinterpret_cast<void*>(to), reinterpret_cast<const void*>(first), last - first);
  }
  s.gpr[RAX] = to;
}

}  // namespace

PES_REPLACE(140A78480, MergeBack,
            {s.rd(s.gpr[RSP] + 0x28, 8) - ((s.gpr[RDX] - s.gpr[RCX]) + (s.gpr[R9] - s.gpr[R8])), (s.gpr[RDX] - s.gpr[RCX]) + (s.gpr[R9] - s.gpr[R8])})
PES_REPLACE(14063BC10, MergeChunks, {s.gpr[R8] + 0x20, 8})
