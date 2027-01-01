// Between PES's match and merge.hpp: 0x14063B300 (two runs as begin and end, out, the comparison, and whether the second run's rest is
// to be left) answers the end of what it wrote.
#include <cstdint>
#include <cstring>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "merge.hpp"

#define PES_FUNCTIONS(X) \
  X(14063C060)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::merge_records;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x48;  // PES's stack below its caller's
constexpr uint64_t kOut = 0x28, kComparison = 0x30, kLeaveSecond = 0x38;  // arguments, from the entry

void MergeReplaced(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  uint64_t first = s.gpr[RCX], second = s.gpr[R8];
  const uint64_t first_end = s.gpr[RDX], second_end = s.gpr[R9];
  const uint64_t comparison = At<uint64_t>(entry + kComparison);
  const bool leave_second = At<uint8_t>(entry + kLeaveSecond) != 0;
  s.gpr[RSP] = entry - kFrame;
  const auto comes_first = [&](uint64_t a, uint64_t b) {
    return CallFromPesFrame<bool>(s, pes_dispatch_lookup(At<uint64_t>(comparison)).fn, a, b);
  };
  const auto copy = [](uint64_t to, uint64_t from) {
    std::memmove(reinterpret_cast<void*>(to), reinterpret_cast<const void*>(from), Numbers::kBytes);
  };
  uint64_t out = Merge(first, first_end, second, second_end, At<uint64_t>(entry + kOut), comes_first, copy);
  out = CallFromPesFrame<uint64_t>(s, pes_fn_14063C060, first, first_end, out);
  if (!leave_second) out = CallFromPesFrame<uint64_t>(s, pes_fn_14063C060, second, second_end, out);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = out;
}

}  // namespace

PES_REPLACE_ANSWERS(14063B300, MergeReplaced, 8,
                    {At<uint64_t>(s.gpr[RSP] + kOut), (s.gpr[RDX] - s.gpr[RCX]) + (s.gpr[R9] - s.gpr[R8])})
