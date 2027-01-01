// Between PES's match and correct.hpp.
#include "../pes_replace.hpp"
#include "correct.hpp"

namespace {

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };

// (action, asker) -> action
void Correction(PesState& s) {
  constexpr uint64_t kBelow = 0x28;  // one register and 0x20 bytes
  const uint32_t action = uint32_t(s.gpr[RCX]);
  const uint64_t asker = s.gpr[RDX];
  s.gpr[RSP] -= kBelow;
  const uint32_t answer = pes::action_correction::Correct(s, action, asker);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = answer;
}

}  // namespace

PES_REPLACE_ANSWERS(1409F5260, Correction, 4, )
