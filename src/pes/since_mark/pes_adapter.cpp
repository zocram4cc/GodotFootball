// 0x140A4C610: how many seconds until the frame the analysis noted (+0x25930 whether, +0x2593C the frame), if it is still to come.
#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"

void pes_fn_141E532D0(PesState& s);

namespace {

constexpr uint64_t kTeamsAnalysis = 0x18, kNoted = 0x25930, kNotedFrame = 0x2593C, kMatchSettings = 0x270, kFrame = 0x1198;
constexpr uint64_t kEntryBelow = 0x38;  // one register and 0x30 bytes

// (teams, out seconds) -> whether
void UntilNoted(PesState& s) {
  using pes::At;
  enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
  const uint64_t analysis = At<uint64_t>(s.gpr[RCX] + kTeamsAnalysis), out = s.gpr[RDX];
  const auto no = [&] { s.gpr[RAX] &= ~uint64_t{0xFF}; };
  if (analysis == 0) return no();
  const uint64_t settings = At<uint64_t>(pes::carrier::Main() + kMatchSettings);
  if (settings == 0 || At<uint8_t>(analysis + kNoted) == 0) return no();
  const uint32_t noted = At<uint32_t>(analysis + kNotedFrame), now = At<uint32_t>(settings + kFrame);
  if (noted < now) return no();
  const float frames = float(noted - now);
  s.gpr[RSP] -= kEntryBelow;
  const float rate = pes::CallFromPesFrame<float>(s, pes_fn_141E532D0);
  s.gpr[RSP] += kEntryBelow;
  At<float>(out) = frames / rate;
  s.gpr[RAX] = 1;
}

}  // namespace

PES_REPLACE_ANSWERS(140A4C610, UntilNoted, 1, {s.gpr[2], 4})
