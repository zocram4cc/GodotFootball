// Between PES's match and way.hpp.
#include "../pes_replace.hpp"
#include "way.hpp"

namespace {

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

// (asker, man, point) -> whether
void Through(PesState& s) {
  constexpr uint64_t kBelow = 0x638;  // four registers and 0x618 bytes
  const uint64_t asker = s.gpr[RCX], point = s.gpr[R8];
  const int32_t man = int32_t(s.gpr[RDX]);
  s.gpr[RSP] -= kBelow;
  const bool open = pes::run_through::Open(s, asker, man, point);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = open;
}

}  // namespace

PES_REPLACE_ANSWERS(1405AABA0, Through, 1, )
