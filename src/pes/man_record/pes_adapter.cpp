// Between PES's match and record.hpp.
#include "../pes_replace.hpp"
#include "record.hpp"

namespace {

enum Register { RCX = 1, RDX = 2, RSP = 4 };

// (brain, record)
void Record(PesState& s) {
  constexpr uint64_t kBelow = 0x108;  // five registers and 0xE0 bytes
  const uint64_t brain = s.gpr[RCX], record = s.gpr[RDX];
  s.gpr[RSP] -= kBelow;
  pes::man_record::Update(s, brain, record);
  s.gpr[RSP] += kBelow;
}

}  // namespace

PES_REPLACE(14092D580, Record, {s.gpr[RDX], 0x14B0}, {s.gpr[RCX] + 0xC774, 4}, {s.gpr[RCX] + 0xC8 + 0x5D0, 8}, {s.gpr[RCX] + 0xC8 + 0x6B8, 4})
