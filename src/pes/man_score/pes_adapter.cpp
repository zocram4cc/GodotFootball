// Between PES's match and rules.hpp (0x140923FB0): (a man, the teams) -> his score as a byte.
#include <cmath>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X) X(140A71500) X(140A6E470) X(140A57800) X(140A71260) X(140A71520)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using namespace pes::man_score;
namespace touch = pes::touch;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0x158;                                       // PES's stack below its caller's
constexpr uint64_t kMatchKind = 0x1554, kMatchFirstLeftOut = 0x173C, kMatchSecondLeftOut = 0x1740;
constexpr uint64_t kAnalysisKept = 0xB2;                                 // in the side's block: a byte for each man
constexpr uint64_t kAnalysisPlaceAway = 0x40, kAnalysisPlaceHome = 0x54;  // a place along the pitch (OPEN)
constexpr uint64_t kAnalysisBall = 0x2470C, kBallRanks = 0xB2;           // the men by their squared distance to the ball

uint8_t ScoreOf(PesState& s, int32_t man, uint64_t teams) {
  const uint64_t analysis = At<uint64_t>(teams + touch::kTeamsAnalysis);
  const uint64_t match = touch::Match();
  const bool second_side = man >= 11 && man < 22;
  const auto side_byte = [&](int side) {
    return uint32_t{At<uint8_t>(touch::TeamOf(s, side) + touch::kTeamForward)};
  };
  if (At<int32_t>(match + touch::kMatchPlay) == touch::kGoesOn) {
    const uint64_t block = CallFromPesFrame<uint64_t>(s, pes_fn_140A71500, analysis, side_byte(second_side ? 0 : 1));
    const uint8_t kept = uint32_t(man) <= 21 ? At<uint8_t>(block + kAnalysisKept + uint32_t(man)) : uint8_t{0};
    return static_cast<uint8_t>(100 - kept);
  }

  const float half_length = At<float>(At<uint64_t>(touch::Main() + touch::kMainField));
  const touch::Motion& motion = touch::MotionOf(s, man);
  const uint64_t body = touch::AddressOf(touch::DoingOf(s, man));
  if (CallFromPesFrame<bool>(s, pes_fn_140A6E470, int32_t{At<int8_t>(body + 1)})) return 0;
  if (At<int32_t>(match + kMatchFirstLeftOut) == man || At<int32_t>(match + kMatchSecondLeftOut) == man) return 0;

  const float place = At<float>(analysis + (second_side ? kAnalysisPlaceAway : kAnalysisPlaceHome));
  const float near_the_place = Nearness(std::fabs(place - motion.at.x), half_length);
  float squared = 0.0f;
  if (uint32_t(man) <= 21) {
    const uint64_t rank = At<uint8_t>(analysis + kAnalysisBall + kBallRanks + uint32_t(man)) + (man < 11 ? 0u : 11u);
    squared = At<float>(analysis + kAnalysisBall + rank * 8 + 4);
  }
  const float near_the_ball = Nearness(std::sqrt(squared), half_length);

  CallFromPesFrame<void>(s, pes_fn_140A57800, At<uint64_t>(touch::Main() + touch::kMainBall));
  const uint32_t side = side_byte(second_side ? 1 : 0);
  const float his = At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140A71260, analysis, side) + int64_t{man} * 4);
  float third = FacingPart(his, CallFromPesFrame<float>(s, pes_fn_140A71520, analysis, side));
  const int32_t kind = At<int32_t>(match + kMatchKind);
  if (kind == kPes.kind_across) third = AcrossPart(motion.at.z);
  return Score(near_the_place, near_the_ball, third, kind);
}

void AskedHisScore(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  const int32_t man = static_cast<int32_t>(s.gpr[RCX]);
  const uint64_t teams = s.gpr[RDX];
  s.gpr[RSP] = entry - kFrame;
  const uint8_t score = ScoreOf(s, man, teams);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = score;
}

}  // namespace

PES_REPLACE_ANSWERS(140923FB0, AskedHisScore, 1)
