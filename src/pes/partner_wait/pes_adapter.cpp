// Between PES's match and wait.hpp.
#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "wait.hpp"

void pes_fn_141E5D4C0(PesState& s);
void pes_fn_140A62140(PesState& s);

namespace {

constexpr uint64_t kTuning = 186, kLongestWait = 0x8C;
constexpr uint64_t kEntryBelow = 0x88;  // five registers and 0x60 bytes

// (context, asked, memory)
void CountDown(PesState& s) {
  using pes::At;
  using namespace pes::partner_wait;
  enum Register { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
  const uint64_t context = s.gpr[RCX];
  const Asked& asked = At<const Asked>(s.gpr[RDX]);
  Memory& memory = At<Memory>(s.gpr[R8]);
  s.gpr[RSP] -= kEntryBelow;
  const uint64_t tuning = pes::CallFromPesFrame<uint64_t>(s, pes_fn_141E5D4C0, At<uint64_t>(context + 8), kTuning);
  Count(
      kPes, asked, memory,
      [&](uint32_t partner) {
        const uint32_t base = At<uint32_t>(context + 0x10) * 11;
        return pes::CallFromPesFrame<uint8_t>(s, pes_fn_140A62140, At<uint64_t>(context), base + partner, base + asked.man);
      },
      At<float>(tuning + kLongestWait));
  s.gpr[RSP] += kEntryBelow;
}

}  // namespace

PES_REPLACE(140631B60, CountDown, {s.gpr[8], sizeof(pes::partner_wait::Memory)})
