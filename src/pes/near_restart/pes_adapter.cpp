// Between PES's match and score.hpp: 0x140621550.
#include <cmath>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "score.hpp"

namespace {

using namespace pes::defence;
using namespace pes::near_restart;
using pes::At;
using pes::CallFromPesFrame;

constexpr uint64_t kFrame = 0x48;  // PES's own stack below the return address: one push and 0x40
constexpr uint64_t kPlace = 0x55C, kTeamWay = 0x254, kPitch = 0x2AA8, kBoxLine = 0x18, kTeamsSide = 0x10;
constexpr uint64_t kMatchRestartKind = 0x1554, kMatchSpot = 0x155C;

void Raise(PesState& s, uint64_t teams, uint64_t man, float& best) {
  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  if (At<int32_t>(match + kMatchRestartKind) != kPes.restart) return;
  const float box_line = At<float>(At<uint64_t>(Main() + kPitch) + kBoxLine);
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), At<uint32_t>(teams + kTeamsSide));
  const float by_depth = ByDepth(float(At<int8_t>(team + kTeamWay)) * At<float>(match + kMatchSpot), box_line);
  const uint64_t motion = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), At<uint32_t>(man));
  const float x = At<float>(match + kMatchSpot) - At<float>(motion + kPlace);
  const float z = At<float>(match + kMatchSpot + 8) - At<float>(motion + kPlace + 8);
  const float score = by_depth * kPes.most * ByDistance(std::sqrt(z * z + x * x));
  if (!(score <= best)) best = score;
}

void RaiseByNearness(PesState& s) {
  const uint64_t teams = s.gpr[1], man = s.gpr[2], stack = s.gpr[4];
  float& best = At<float>(s.gpr[8]);
  s.gpr[4] = stack - kFrame;
  Raise(s, teams, man, best);
  s.gpr[4] = stack;
}

}  // namespace

PES_REPLACE(140621550, RaiseByNearness, {s.gpr[8], 4}, {s.gpr[4] + 8, 0x10, true})
