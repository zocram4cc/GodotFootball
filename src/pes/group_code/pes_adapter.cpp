// Between PES's match and code.hpp.
#include "../pes_replace.hpp"
#include "code.hpp"

namespace {

enum Register { RAX = 0, RCX = 1, RDX = 2 };

// (group, variant) -> code
void CodeOfPair(PesState& s) { s.gpr[RAX] = pes::group_code::Code(uint32_t(s.gpr[RCX]), int32_t(s.gpr[RDX])); }

}  // namespace

PES_REPLACE_ANSWERS(14063D8E0, CodeOfPair, 4, )
