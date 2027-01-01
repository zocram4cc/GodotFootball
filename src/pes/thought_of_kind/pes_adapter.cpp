// Between PES's match and thought.hpp: 0x1421105B0, (the brain, the kind) -> the thought's address.
#include <cstdint>

#include "../pes_replace.hpp"
#include "thought.hpp"

namespace {

enum { RAX = 0, RCX = 1, RDX = 2 };

void ThoughtOf(PesState& s) { s.gpr[RAX] = pes::thought_of_kind::ThoughtOfKind(s.gpr[RCX], uint32_t(s.gpr[RDX])); }

}  // namespace

PES_REPLACE_ANSWERS(1421105B0, ThoughtOf, 8)
