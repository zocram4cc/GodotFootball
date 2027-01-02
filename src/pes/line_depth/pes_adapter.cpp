// Where a line of a team stands (0x140687820), read from PES's memory. See README.md.
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "numbers.hpp"

void pes_fn_140A48A10(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::line_depth::kNumbers;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::Main;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

constexpr uint64_t kFrameBytes = 0xA8, kOwnTeam = 0x10, kAnalysis = 0x20, kSide = 0x110, kBodyPlace = 0x55C, kTeamForward = 0x254;
constexpr uint64_t kAnalysisLines = 0x38, kAnalysisDepthLines = 0x44, kSideBytes = 0x14;
// In the team's block handed in.
constexpr uint64_t kManCounts = 0x3FB8, kLineValues = 0x7B14, kLineBytes = 20, kLineValue = 0x7B24, kManLine = 0x7B88, kLineOffset = 0x7D58;

float Reckon(PesState& s, uint64_t object, uint64_t block, int32_t line) {
  const int32_t side = At<int32_t>(object + kSide);
  if (line == kNumbers.line_from_analysis) return At<float>(At<uint64_t>(object + kAnalysis) + int64_t(side) * kSideBytes + kAnalysisLines);
  const uint8_t forward = At<uint8_t>(At<uint64_t>(object + kOwnTeam) + kTeamForward);
  float expected;
  if (line == kNumbers.line_of_the_depth_lines) {
    expected = At<float>(At<uint64_t>(object + kAnalysis) + int64_t(side) * kSideBytes + kAnalysisDepthLines);
  } else {
    const float value = At<float>(block + kLineValue);
    const float blended = (value - value) * kNumbers.share / kNumbers.share_of + value;
    expected = std::fabs(blended - At<float>(block + kLineValues)) * float(int8_t(forward)) + At<float>(block + kLineOffset);
  }

  float sum = 0.0f;
  uint8_t count = 0;
  for (int i = 0; i < kTeamSize; ++i) {
    if (At<uint32_t>(block + kManCounts + 4 * i) == 0) continue;
    const uint32_t player = uint32_t(side * kTeamSize + i);
    const uint32_t slot = player < uint32_t(kPlayers) ? player % kTeamSize : 0;
    if (At<int32_t>(block + kManLine + 8 * slot) != line) continue;
    float x = At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), player) + kBodyPlace);
    const float off = x - expected;
    if (std::fabs(off) > kNumbers.man_counts_within_m)  // a difference that is not a number keeps his own place, as PES's jump does
      x = (0.0f > off ? -1.0f : 1.0f) * kNumbers.man_counts_within_m + expected;
    sum += x;
    ++count;
  }
  if (count == 0) return At<float>(block + kLineValues + int64_t(line) * kLineBytes);
  return sum / float(count);
}

// (the object, the team's block, the line) -> its x
void WhereTheLineStands(PesState& s) {
  const uint64_t object = s.gpr[RCX], block = s.gpr[RDX];
  const int32_t line = int32_t(s.gpr[R8]);
  s.gpr[RSP] -= kFrameBytes;
  const float x = Reckon(s, object, block, line);
  s.gpr[RSP] += kFrameBytes;
  s.set_x_f32(0, x);
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(140687820, WhereTheLineStands)
