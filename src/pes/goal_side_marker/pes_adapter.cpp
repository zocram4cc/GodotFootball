// Between PES's match and rules.hpp (0x140644FE0): (the match's AI, the man) -> whether he is marked goal side.
#include <cmath>
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X) X(140A627E0) X(140A92D40) X(14043A0A0) X(140A62850) X(140A53DA0) X(140439EF0) X(140439FE0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::touch::AddressOf;
using pes::touch::Main;
using pes::touch::Vec3;
using namespace pes::goal_side_marker;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0x100;  // PES's stack below its caller's
constexpr uint64_t kFieldGoalHalfWidth = 0x08, kFieldGoalAreaLine = 0x10, kFieldBoxLine = 0x18, kFieldBoxHalfWidth = 0x1C;

bool IsMarkedGoalSide(PesState& s, uint64_t teams, uint32_t man) {
  const Numbers& n = kPes;
  const uint64_t analysis = At<uint64_t>(teams + pes::touch::kTeamsAnalysis);
  if (CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, teams, 0) >= 22 && At<uint32_t>(analysis + pes::touch::kAnalysisPassedTo) >= 22) return false;
  const uint64_t team = pes::touch::TeamOf(s, man >= 11 && man < 22);
  const uint64_t field = At<uint64_t>(Main() + pes::touch::kMainField);
  const float box_line = At<float>(field + kFieldBoxLine), forward = At<int8_t>(team + pes::touch::kTeamForward);
  const Vec3& ball = At<Vec3>(analysis + pes::touch::kAnalysisBall);
  if (!IsTheBallDeep(forward, ball.x, box_line)) return false;
  const Vec3& at = pes::touch::MotionOf(s, man).at;
  if (IsCloseToABallInTheMiddle(ball.z, at.z, At<float>(field + kFieldBoxHalfWidth))) return false;

  float from_ball = 0.0f;  // 0 to 360, 0 where they meet
  if (!(at.z == ball.z && at.x == ball.x)) {
    from_ball = CallFromPesFrame<float>(s, pes_fn_140A92D40, at.x - ball.x, at.z - ball.z);
    if (0.0f > from_ball) from_ball += 6.2831855f;
    from_ball *= 57.295776f;
  }
  const float attack = At<float>(team + pes::touch::kTeamHeading);
  if (n.off_the_attack > std::fabs(CallFromPesFrame<float>(s, pes_fn_14043A0A0, from_ball, attack))) return false;

  const uint32_t opponent = CallFromPesFrame<uint32_t>(s, pes_fn_140A62850, teams, man);
  if (opponent >= 22) return false;
  if (!CallFromPesFrame<bool>(s, pes_fn_140A53DA0, teams, opponent, AddressOf(at), attack, n.cone, n.reach, 0.0f) &&
      !CallFromPesFrame<bool>(s, pes_fn_140A53DA0, teams, opponent, AddressOf(at), attack, n.wide_cone, n.near_reach, 0.0f))
    return false;

  if (!(At<float>(field + kFieldGoalAreaLine) - n.short_of_goal_area_line <= forward * at.x)) {
    const float to_him = CallFromPesFrame<float>(s, pes_fn_140439EF0, AddressOf(at), AddressOf(pes::touch::MotionOf(s, opponent).at));
    const float to_ball = CallFromPesFrame<float>(s, pes_fn_140439EF0, AddressOf(at), AddressOf(ball));
    const float turn_to_him = CallFromPesFrame<float>(s, pes_fn_14043A0A0, attack, to_him);
    const float turn_to_ball = CallFromPesFrame<float>(s, pes_fn_14043A0A0, attack, to_ball);
    if (IsTheOpponentBetweenHimAndTheBall(turn_to_him, turn_to_ball)) return false;
  }

  if (!IsOutsideThePostsOnTheBallSide(forward, at.x, at.z, ball.z, box_line, At<float>(field + kFieldGoalHalfWidth))) return true;
  const Vec3& theirs = pes::touch::MotionOf(s, opponent).at;
  if (std::fabs(theirs.z) > std::fabs(at.z)) return false;
  const float to_him = CallFromPesFrame<float>(s, pes_fn_140439FE0, analysis, man, opponent);
  return n.opponent_off_least <= std::fabs(CallFromPesFrame<float>(s, pes_fn_14043A0A0, to_him, attack));
}

void AskedIfMarked(PesState& s) {
  const uint64_t teams = s.gpr[RCX], entry = s.gpr[RSP];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] = entry - kFrame;
  const bool marked = IsMarkedGoalSide(s, teams, man);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = marked;
}

}  // namespace

PES_REPLACE_ANSWERS(140644FE0, AskedIfMarked, 1)
