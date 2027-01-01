// Between PES's match and merge.hpp.
#include "../marking/marking.hpp"
#include "../pes_replace.hpp"
#include "merge.hpp"

namespace {

using namespace pes::ranking_merge;
using pes::At;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

Entry* EntryAt(uint64_t address) { return &At<Entry>(address); }

// (first, its end, second, its end, out, second already in place) -> end
void Ask(PesState& s) {
  const uint64_t out = s.rd(s.gpr[RSP] + 0x28, 8);
  const bool in_place = uint8_t(s.rd(s.gpr[RSP] + 0x38, 1)) != 0;
  Entry* const end = Merge(EntryAt(s.gpr[RCX]), EntryAt(s.gpr[RDX]), EntryAt(s.gpr[R8]), EntryAt(s.gpr[R9]), EntryAt(out), in_place);
  s.gpr[RAX] = out + uint64_t(end - EntryAt(out)) * sizeof(Entry);
}

}  // namespace

PES_REPLACE_ANSWERS(140A78640, Ask, 8, {s.rd(s.gpr[RSP] + 0x28, 8), (s.gpr[RDX] - s.gpr[RCX]) + (s.gpr[R9] - s.gpr[R8])})
