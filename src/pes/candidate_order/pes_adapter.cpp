// Between PES's sort and order.hpp.
#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "order.hpp"

namespace {

// (one, other) -> whether one comes first
void Compare(PesState& s) {
  enum Register { RAX = 0, RCX = 1, RDX = 2 };
  using pes::candidate_order::Entry;
  s.gpr[RAX] = pes::candidate_order::Before(pes::At<const Entry>(s.gpr[RCX]), pes::At<const Entry>(s.gpr[RDX]));
}

}  // namespace

PES_REPLACE_ANSWERS(140520390, Compare, 1)
