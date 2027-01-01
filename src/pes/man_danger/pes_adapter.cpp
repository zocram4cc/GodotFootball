// Between PES's match and man_danger.hpp (0x1405296B0).
#include <bit>
#include <cmath>
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "man_danger.hpp"

#define PES_FUNCTIONS(X) X(140A48A10) X(140A48A30) X(140A48910) X(1415A1780) X(140A92D40) X(140439E50) X(140A627E0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::Call;

enum { RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0xF8, kAiAnalysis = 0x18, kAnalysisBall = 0x2482C, kAnalysisLine = 0x44, kAnalysisLineStride = 20;
constexpr uint64_t kTeamHeading = 0x250, kTeamForward = 0x254, kTeamHolder = 0x78, kRecordFacing = 0x124;
constexpr float kDegreesPerRadian = 57.2957763671875f, kTwoPi = 6.2831854820251465f;

// Between two bearings, 0 to 180, as PES takes it here.
float Apart(float from, float to) {
  float d = to - from;
  if (std::fabs(d) > 180.f) d -= (0 > d ? -1.f : 1.f) * 360.f;
  return std::fabs(d);
}

float Danger(PesState& s, uint64_t ai, uint32_t man) {
  using namespace pes::man_danger;
  const Numbers n;
  const uint64_t analysis = At<uint64_t>(ai + kAiAnalysis);
  const uint64_t motion = Call<uint64_t>(s, pes_fn_140A48A10, Main(), man);
  const Vec3& ball = At<Vec3>(analysis + kAnalysisBall);
  const Vec3 at = At<Vec3>(motion + kMotionPosition);
  const float from_ball = Call<float>(s, pes_fn_1415A1780, Squared(at.x - ball.x, at.z - ball.z));
  float bearing = 0;
  if (at.z != ball.z || at.x != ball.x) {
    bearing = Call<float>(s, pes_fn_140A92D40, at.x - ball.x, at.z - ball.z);
    if (0 > bearing) bearing += kTwoPi;
    bearing *= kDegreesPerRadian;
  }
  const uint32_t other = uint32_t(SideOf(man)) ^ 1;
  const float line = At<float>(At<uint64_t>(ai + kAiAnalysis) + kAnalysisLine + kAnalysisLineStride * other);
  const uint64_t his_team = Call<uint64_t>(s, pes_fn_140A48A30, Main(), other <= 1 ? other ^ 1 : 0);
  const Vec3 goal{line, 0, 0};
  float to_goal = 0;
  Call(s, pes_fn_140439E50, AddressOf(to_goal), AddressOf(ball), AddressOf(goal));
  float wrapped = bearing;
  if (0 > wrapped) wrapped += 360.f;
  else if (wrapped >= 360.f) wrapped -= 360.f;
  const float goalward = Falling(Apart(wrapped, to_goal), n.goalward_deg);
  const float ahead = Falling(std::fabs(pes::TurnFromTo(bearing, At<float>(his_team + kTeamHeading))), n.ahead_deg);
  const float near_the_ball = Falling(from_ball, n.from_ball_m);
  const float ball_wide = Rising(std::fabs(ball.z), n.ball_wide_m);
  const float way = float(At<int8_t>(Call<uint64_t>(s, pes_fn_140A48A30, Main(), other) + kTeamForward));
  const float at_the_line = Falling(way * At<Vec3>(motion + kMotionPosition).x - way * line, n.short_of_line_m);

  uint32_t holder = Call<uint32_t>(s, pes_fn_140A627E0, ai, 0);
  if (holder >= kPlayers) {
    const uint64_t team = Call<uint64_t>(s, pes_fn_140A48A30, Main(), other <= 1 ? other ^ 1 : 0);
    holder = At<uint32_t>(team + kTeamHolder);
  }
  if (holder >= kPlayers) return Loose(near_the_ball, at_the_line, ball_wide, goalward, ahead);
  const float facing = At<float>(Call<uint64_t>(s, pes_fn_140A48910, Main(), holder) + kRecordFacing);
  const Vec3 him = At<Vec3>(Call<uint64_t>(s, pes_fn_140A48A10, Main(), holder) + kMotionPosition);
  float to_man = 0;
  Call(s, pes_fn_140439E50, AddressOf(to_man), AddressOf(him), motion + kMotionPosition);
  return WithAHolder(from_ball, Apart(facing, to_man), at_the_line, n);
}

// (what the computer's team knows, a man)
void HowDangerousIsHe(PesState& s) {
  const uint64_t ai = s.gpr[RCX], entry = s.gpr[RSP];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] = entry - kFrame;
  const float danger = Danger(s, ai, man);
  s.gpr[RSP] = entry;
  s.xmm[0][0] = std::bit_cast<uint32_t>(danger), s.xmm[0][1] = 0;
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(1405296B0, HowDangerousIsHe)
