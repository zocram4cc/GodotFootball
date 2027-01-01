// Between PES's match and heading.hpp (0x1409F2820).
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "heading.hpp"

void pes_fn_140A48A30(PesState& s);
void pes_fn_140A71520(PesState& s);
void pes_fn_140A71260(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0x48;  // PES's stack below its caller's
constexpr uint64_t kPlayers = 0x1436F3DC8, kMatchAnalysis = 0x18, kTeamDirection = 0x254;

// (the match's teams, where his number stands) -> degrees
void HeldHeading(PesState& s) {
  const uint64_t entry = s.gpr[RSP], match = s.gpr[RCX], who = s.gpr[RDX];
  s.gpr[RSP] = entry - kFrame;
  const int man = At<int32_t>(who);
  const uint64_t analysis = At<uint64_t>(match + kMatchAnalysis);
  const uint32_t side = man >= 11 && man < 22 ? 1 : 0;
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, At<uint64_t>(kPlayers), side);
  const float forward = CallFromPesFrame<float>(s, pes_fn_140A71520, analysis, uint32_t(At<uint8_t>(team + kTeamDirection)));
  const int again = At<int32_t>(who);
  const uint64_t listed = CallFromPesFrame<uint64_t>(s, pes_fn_140A71260, analysis, uint32_t(At<uint8_t>(team + kTeamDirection)));
  const float way = pes::held_heading::Heading(forward, At<float>(listed + int64_t(again) * 4));
  s.gpr[RSP] = entry;
  s.set_x_f32(0, way);
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(1409F2820, HeldHeading)
