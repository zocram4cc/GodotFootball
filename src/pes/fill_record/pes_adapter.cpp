// 0x14050EE40 fills one record from its 17 arguments and marks it set. No rule and no number; the meaning of most fields is OPEN.
#include <cstdint>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"

namespace {

using pes::At;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

void Fill(PesState& s) {
  const uint64_t record = s.gpr[RCX];
  const auto arg = [&](int n) { return s.gpr[RSP] + 8ull * n; };  // n from 5: where the n-th argument lies
  At<uint32_t>(record + 0x14) = uint32_t(s.gpr[RDX]);
  At<uint32_t>(record + 0x18) = uint32_t(s.gpr[R8]);
  At<uint32_t>(record + 0x20) = At<uint32_t>(arg(5));
  At<uint32_t>(record + 0x1C) = uint32_t(s.gpr[R9]);
  At<uint32_t>(record + 0x24) = At<uint32_t>(arg(6));
  const uint64_t place = At<uint64_t>(arg(7));
  if (record + 0x34 != place)
    for (int k = 0; k < 12; k += 4) At<uint32_t>(record + 0x34 + k) = At<uint32_t>(place + k);
  At<uint32_t>(record + 0x28) = At<uint32_t>(arg(8));
  At<uint32_t>(record + 0x2C) = At<uint32_t>(arg(9));
  At<uint8_t>(record + 0x30) = At<uint8_t>(arg(10));
  At<uint32_t>(record + 0x40) = At<uint32_t>(arg(12));
  At<uint32_t>(record + 0x44) = At<uint32_t>(arg(13));
  At<uint32_t>(record + 0x50) = At<uint32_t>(arg(14));
  At<uint8_t>(record + 0x48) = At<uint8_t>(arg(16));
  At<uint8_t>(record + 0x54) = At<uint8_t>(arg(15));
  At<uint32_t>(record + 0x10) = At<uint32_t>(arg(11));
  At<uint32_t>(record + 0x4C) = At<uint32_t>(arg(17));
  At<uint8_t>(record + 0x55) = 0;
  At<uint8_t>(record + 0x8) = 1;
  s.gpr[RAX] = At<uint32_t>(arg(11));  // no answer: what PES loads last, which 0x1405B6660 hands on
}

}  // namespace

PES_REPLACE_ANSWERS(14050EE40, Fill, 4, {s.gpr[RCX] + 8, 0x4E})
