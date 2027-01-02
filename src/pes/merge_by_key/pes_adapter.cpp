// 0x140A78700: a library merge, no decision of a player: two runs of pairs, each ascending by the float in the second half, into a
// list; of equals the first run's goes first.
#include <cstddef>
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"

void pes_fn_1408C8220(PesState& s);
void pes_fn_140227930(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::carrier::AddressOf;

// PES's output iterator: its own buffer, and the list it appends to.
struct Appender {
  uint64_t buffer, unknown[3];
  uint64_t list;
};

constexpr uint64_t kListEnd = 0x08, kListReached = 0x10;
constexpr uint64_t kEntryBelow = 0x98;  // three registers and 0x80 bytes

void Append(uint64_t list, uint64_t pair) {
  const uint64_t end = At<uint64_t>(list + kListEnd);
  const bool inside = end < At<uint64_t>(list + kListReached);
  if (inside || end != 0) At<uint64_t>(end) = At<uint64_t>(pair);
  At<uint64_t>(list + kListEnd) = end + 8;
  if (!inside) At<uint64_t>(list + kListReached) = end + 8;
}

// The rest of one run.
void Rest(PesState& s, Appender& to, uint64_t first, uint64_t last) {
  Appender from{0, {}, to.list};
  Appender result{};
  const uint64_t answer =
      CallFromPesFrame<uint64_t>(s, pes_fn_1408C8220, AddressOf(result), first, last, AddressOf(from));
  to.list = At<Appender>(answer).list;
  if (result.buffer != 0) CallFromPesFrame(s, pes_fn_140227930, result.buffer);
}

// For the check: the list appended to, and how much both runs together are (all that can be appended to it).
uint64_t ListOf(PesState& s) { return At<uint64_t>(s.rd(s.gpr[4] + 0x30, 8) + offsetof(Appender, list)); }
uint64_t BothRuns(PesState& s) { return (s.gpr[8] - s.gpr[2]) + (s.rd(s.gpr[4] + 0x28, 8) - s.gpr[9]); }

// (out, first, last, second first, second last, appender, ., whether the second run's rest is left out) -> out
void Merge(PesState& s) {
  enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
  const uint64_t out = s.gpr[RCX], a_end = s.gpr[R8];
  uint64_t a = s.gpr[RDX], b = s.gpr[R9];
  const uint64_t b_end = s.rd(s.gpr[RSP] + 0x28, 8);
  Appender& to = At<Appender>(s.rd(s.gpr[RSP] + 0x30, 8));
  const bool first_rest_only = s.rd(s.gpr[RSP] + 0x40, 1) != 0;
  s.gpr[RSP] -= kEntryBelow;
  while (a != a_end && b != b_end) {
      if (At<float>(a + 4) > At<float>(b + 4)) {
        Append(to.list, b);
        b += 8;
      } else {
        Append(to.list, a);
        a += 8;
      }
    }
  Rest(s, to, a, a_end);
  if (!first_rest_only) Rest(s, to, b, b_end);
  At<Appender>(out) = {0, {}, to.list};
  if (to.buffer != 0) CallFromPesFrame(s, pes_fn_140227930, to.buffer);
  s.gpr[RSP] += kEntryBelow;
  s.gpr[RAX] = out;
}

}  // namespace

PES_REPLACE_ANSWERS(140A78700, Merge, 8, {s.gpr[1], sizeof(Appender)}, {ListOf(s) + kListEnd, 16}, {At<uint64_t>(ListOf(s) + kListEnd), BothRuns(s)},
                    {s.rd(s.gpr[4] + 0x30, 8) + offsetof(Appender, list), 8})  // its list, written back
