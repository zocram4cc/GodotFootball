// Between PES's match and due.hpp (0x142117370): (the round, whose turn, is it new)
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "due.hpp"

void pes_fn_141E532E0(PesState& s);

namespace {

enum { RCX = 1, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x28;

void WhichThoughtsAreDue(PesState& s) {
  const pes::thoughts_due::Numbers n;
  const uint64_t entry = s.gpr[RSP];
  pes::thoughts_due::Round& round = pes::At<pes::thoughts_due::Round>(s.gpr[RCX]);
  pes::thoughts_due::StartOver(round, uint8_t(s.gpr[R8]) != 0, n);
  s.gpr[RSP] = entry - kFrame;
  pes::CallFromPesFrame(s, pes_fn_141E532E0);  // PES asks and does not use it
  s.gpr[RSP] = entry;
  pes::thoughts_due::NextStep(round, n);
}

}  // namespace

PES_REPLACE(142117370, WhichThoughtsAreDue, {s.gpr[RCX], 8})
