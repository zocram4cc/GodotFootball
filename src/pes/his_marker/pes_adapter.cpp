// Between PES's match and who.hpp.
#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "who.hpp"

void pes_fn_140A48A30(PesState& s);

namespace {

constexpr uint64_t kTeamMarks = 0x558, kMatchSettings = 0x270, kOnPitch = 0x1748;
constexpr uint64_t kEntryBelow = 0x28;  // one register and 0x20 bytes

// (unused, man) -> the opponent who marks him, or 255
void WhoMarksHim(PesState& s) {
  using pes::At;
  using namespace pes::his_marker;
  enum Register { RAX = 0, RDX = 2, RSP = 4 };
  const int32_t man = int32_t(s.gpr[RDX]);
  const int other = TeamOf(man) ^ 1;
  s.gpr[RSP] -= kEntryBelow;
  const uint64_t team = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, pes::carrier::Main(), other);
  s.gpr[RSP] += kEntryBelow;
  const uint64_t on_pitch = At<uint64_t>(pes::carrier::Main() + kMatchSettings) + kOnPitch;
  s.gpr[RAX] = WhoMarks(man, other, &At<const int32_t>(team + kTeamMarks),
                        [&](uint32_t opponent) { return opponent <= 21 && At<uint8_t>(on_pitch + opponent) != 0; });
}

}  // namespace

PES_REPLACE_ANSWERS(140A62850, WhoMarksHim, 4)
