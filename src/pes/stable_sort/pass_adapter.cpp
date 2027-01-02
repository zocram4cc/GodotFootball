// (first, last, the other buffer, chunk, count, order): the call of 0x14063BAD0.
#include <cstdint>
#include <cstring>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "merge_pass.hpp"

void pes_fn_14063B300(PesState& s);
void pes_fn_14063BAD0(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x58;  // PES's own room below its caller
constexpr uint64_t kCountAt = 0x28, kOrderAt = 0x30, kBytes = 24;

struct Steps {
  PesState& s;
  const uint64_t first, last, order;
  uint64_t to;

  uint64_t Entry(int64_t n) const { return first + uint64_t(n) * kBytes; }
  void Merge(int64_t from, int64_t middle, int64_t end) {
    to = CallFromPesFrame<uint64_t>(s, pes_fn_14063B300, Entry(from), Entry(middle), Entry(middle), Entry(end), to, order, uint8_t{0});
  }
  void CopyRest(int64_t from) {
    for (uint64_t at = Entry(from); at != last; at += kBytes, to += kBytes) std::memmove(&At<uint8_t>(to), &At<uint8_t>(at), kBytes);
  }
};

void MergePass(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Steps steps{s, s.gpr[RCX], s.gpr[RDX], At<uint64_t>(entry + kOrderAt), s.gpr[R8]};
  const int64_t chunk = int64_t(s.gpr[R9]), count = At<int64_t>(entry + kCountAt);
  s.gpr[RSP] = entry - kFrame;
  pes::stable_sort::MergePass(steps, count, chunk);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ANSWERS(14063BAD0, MergePass, 0, {s.gpr[R8], pes::At<uint64_t>(s.gpr[RSP] + kCountAt) * kBytes})
