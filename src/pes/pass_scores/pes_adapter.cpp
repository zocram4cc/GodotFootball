// Each man of a side scored three ways and the weighted mean of them (0x142137F90). See README.md.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "numbers.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X) \
  X(140A48A30) X(140A62690) X(140A48A10) X(140474C40) X(140A8F860) X(1421376B0) X(142138CF0) X(142138FF0) X(142139410) X(142139080)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::pass_scores::kNumbers;
using pes::pass_scores::Score;
using pes::shape::AddressOf;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kPitch = 0x2AA8, kMainTeams = 0x270, kTeamAttacks = 0x254, kBodyPosition = 0x55C;
constexpr uint64_t kWorkBytes = 0x190, kWorkStart = 0x2C;  // PES's scratch for 0x142139080 (OPEN what it holds)
constexpr uint64_t kFrame = 0x248;
constexpr int kTeam = 11, kMen = 22;

template <typename R = void, typename... A>
R Ask(PesState& s, void (*function)(PesState&), A... arguments) {
  return CallFromPesFrame<R>(s, function, arguments...);
}

void Fill(PesState& s, uint64_t out, uint64_t match_ai, int32_t side, uint64_t settings) {
  const uint64_t main = Main();
  const uint64_t match = At<uint64_t>(main + kMainTeams), pitch = At<uint64_t>(main + kPitch);
  const uint64_t team = Ask<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  float end_x = At<float>(pitch + pes::shape::kPitchGoalLine);
  if (At<uint8_t>(team + kTeamAttacks) != 1) end_x = -end_x;
  const Vec3 goal{end_x, 0.0f, 0.0f};
  const uint32_t other = uint32_t(side) <= 1 ? side == 0 : 0;
  const uint32_t keeper = Ask<uint32_t>(s, pes_fn_140A62690, match_ai, other);
  if (keeper <= 21) {  // asked, not used
    const uint64_t at = Ask<uint64_t>(s, pes_fn_140A48A10, Main(), keeper) + kBodyPosition;
    float angle = 0.0f;
    Ask(s, pes_fn_140474C40, AddressOf(goal), AddressOf(angle), at);
    Ask<float>(s, pes_fn_140A8F860, AddressOf(goal), at);
  }

  alignas(16) uint8_t work[kWorkBytes] = {};
  const uint64_t w = reinterpret_cast<uint64_t>(work);
  Ask(s, pes_fn_1421376B0, w + kWorkStart);
  At<uint64_t>(w) = 0;
  At<uint32_t>(w + 8) = 0;
  At<uint32_t>(w + kWorkStart) = 0;
  Ask(s, pes_fn_142138CF0, w, match_ai, other);

  for (int k = 0; k < kTeam; ++k) {
    const int32_t n = side * kTeam + k;
    if (uint32_t(n) >= uint32_t(kMen) || At<uint8_t>(match + pes::shape::kMatchOnPitch + int64_t(side) * kTeam + k) == 0) continue;
    const uint64_t at = Ask<uint64_t>(s, pes_fn_140A48A10, Main(), n) + kBodyPosition;
    Score& score = At<Score>(out + sizeof(Score) * k);
    score = Score{};
    score.first = Ask<float>(s, pes_fn_142138FF0, match_ai, side, at);
    score.first_weight = kNumbers.first_weight;
    score.second = Ask<float>(s, pes_fn_142139410, match_ai, side, at, settings);
    score.second_weight = kNumbers.second_weight;
    score.third = Ask<float>(s, pes_fn_142139080, match_ai, side, at, w);
    score.third_weight = kNumbers.third_weight;
    pes::pass_scores::Mean(score);
  }
}

// (out, match AI, side, settings)
void ScoreTheSide(PesState& s) {
  const uint64_t rsp = s.gpr[RSP], out = s.gpr[RCX], match_ai = s.gpr[RDX], settings = s.gpr[R9];
  const int32_t side = int32_t(s.gpr[R8]);
  s.gpr[RSP] = rsp - kFrame;
  Fill(s, out, match_ai, side, settings);
  s.gpr[RSP] = rsp;
}

}  // namespace

PES_REPLACE(142137F90, ScoreTheSide, {s.gpr[RCX], 11 * sizeof(Score)})
