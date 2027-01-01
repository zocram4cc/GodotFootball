// 0x140644930 (rcx the match's AI, edx the man): is a cross coming for a man in the middle? The side's man of the ball is out wide and far up, faces and
// moves forward with the way ahead clear, and this man is inside, well across from the ball. UNPROVEN: not built, not compared.
#include <cmath>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"

#define PES_FUNCTIONS(X) X(140A63020) X(140A48A30) X(140A48A10) X(14043A0A0) X(141E532D0) X(140458740) X(140A4E720)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kTeamHeading = 0x250, kTeamForward = 0x254, kAnalysisOfMatchAi = 0x18, kAnalysisBall = 0x2482C, kMainPitch = 0x2AA8,
                   kPitchBox = 0x14, kPitchHalfWidth = 0x1C, kPitchDeep = 0x20, kBodyFacing = 0x554, kBodyPlace = 0x55C;
constexpr float kForward_deg = 65.0f, kSlowStep = 0.6944444f, kWayLength_m = 90.0f, kWayWidth_m = 8.0f, kAcross_m = 7.0f;
constexpr uint64_t kStack = 0x98;

bool Coming(PesState& s, uint64_t matchAi, uint32_t player) {
  const auto pitch = [](uint64_t which) { return At<float>(At<uint64_t>(Main() + kMainPitch) + which); };
  const int side = player >= uint32_t(kTeamSize) && player < kPlayers;
  const uint32_t who = CallFromPesFrame<uint32_t>(s, pes_fn_140A63020, matchAi, side);
  if (who >= kPlayers) return false;
  const uint64_t analysis = At<uint64_t>(matchAi + kAnalysisOfMatchAi);
  const float deep = pitch(kPitchDeep);
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  const Vec3& ball = At<Vec3>(analysis + kAnalysisBall);
  if (deep > float(At<int8_t>(team + kTeamForward)) * ball.x) return false;
  const float wide = std::fabs(ball.z), box = pitch(kPitchBox);
  if (box > wide || wide > pitch(kPitchHalfWidth)) return false;

  const uint64_t his = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), who);
  const float facing = At<float>(his + kBodyFacing);
  const float heading = At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side) + kTeamHeading);
  if (std::fabs(CallFromPesFrame<float>(s, pes_fn_14043A0A0, heading, facing)) > kForward_deg) return false;
  const float rate = CallFromPesFrame<float>(s, pes_fn_141E532D0);
  const float moving = CallFromPesFrame<float>(s, pes_fn_140458740, his, kSlowStep / rate);
  if (std::fabs(CallFromPesFrame<float>(s, pes_fn_14043A0A0, heading, moving)) > kForward_deg) return false;
  if (CallFromPesFrame<bool>(s, pes_fn_140A4E720, matchAi, who, heading, kWayLength_m, kWayWidth_m, 0, 1, 0.0f)) return false;

  const Vec3& he = At<Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), player) + kBodyPlace);
  if (kAcross_m > std::fabs(he.z - ball.z)) return false;
  return !(std::fabs(he.z) > box);
}

void Cross(PesState& s) {
  const uint64_t matchAi = s.gpr[RCX], entry = s.gpr[RSP];
  const uint32_t player = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] = entry - kStack;
  s.gpr[RAX] = Coming(s, matchAi, player);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ANSWERS(140644930, Cross, 1)
