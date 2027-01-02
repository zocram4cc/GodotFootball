// Between PES's match and distance.hpp.
#include <bit>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../pes_call.hpp"
#include "distance.hpp"

void pes_fn_140A57800(PesState& s);

namespace {

using pes::At;
using pes::carrier::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };

constexpr uint64_t kTeamsAnalysis = 0x18, kAnalysisKeeps = 0x25930, kAnalysisSpot = 0x25940;
constexpr uint64_t kFrame = 0x38;

// (teams, out) -> whether there is a spot
void BallToSpot(PesState& s) {
  const uint64_t analysis = At<uint64_t>(s.gpr[RCX] + kTeamsAnalysis), out = s.gpr[RDX];
  const uint64_t ball = analysis == 0 ? 0 : At<uint64_t>(At<uint64_t>(pes::carrier::kMatchMain) + pes::carrier::kMainBall);
  if (ball == 0 || At<uint8_t>(analysis + kAnalysisKeeps) == 0) {
    s.gpr[RAX] = 0;
    return;
  }
  s.gpr[RSP] -= kFrame;
  const Vec3 at = At<Vec3>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A57800, ball));
  s.gpr[RSP] += kFrame;
  s.wr(out, std::bit_cast<uint32_t>(pes::ball_to_point::OverTheGround(At<Vec3>(analysis + kAnalysisSpot), at)), 4);
  s.gpr[RAX] = 1;
}

}  // namespace

PES_REPLACE_ANSWERS(140A4C580, BallToSpot, 1, {s.gpr[RDX], 4})
