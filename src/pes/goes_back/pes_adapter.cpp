// Between PES's match and numbers.hpp: 0x14061B110.
#include <cmath>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X) X(140A401C0) X(140A580A0) X(140A76240) X(14043A0A0) X(140A41B30) X(140A41B80) X(140643A30) X(140A4C720)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::goes_back;
using pes::At;
using pes::CallFromPesFrame;

constexpr uint64_t kFrame = 0x58;  // PES's own stack below the return address: three pushes and 0x40
constexpr uint64_t kPlace = 0x55C, kPitch = 0x2AA8, kBoxLine = 0x18, kTeamHeadingNow = 0x250, kTeamWay = 0x254, kTeamRuns = 0xA2CC, kRunBytes = 52;
constexpr uint64_t kCtxTeam = 0x8, kCtxSide = 0x18;
constexpr uint64_t kTeamRole = 0x4C00, kTeamRanBack = 0x8B1C, kTeamRanSince = 0x8B48, kTeamRanFlag = 0x8C2A, kAnalysisBallAcross = 0x24834;  // INF

template <typename Result = void, typename... Arguments>
Result Ask(PesState& s, void (*function)(PesState&), Arguments... arguments) {
  return CallFromPesFrame<Result>(s, function, arguments...);
}

bool IsGoingBack(PesState& s, uint64_t ctx, uint32_t me) {
  const uint64_t my = Ask<uint64_t>(s, pes_fn_140A48A10, Main(), me);
  const uint64_t pitch = At<uint64_t>(Main() + kPitch);
  uint64_t team = At<uint64_t>(ctx + kCtxTeam);
  const float box_line = At<float>(pitch + kBoxLine);
  const float way = float(At<int8_t>(team + kTeamWay));
  if (box_line - kPes.short_of_the_box > way * At<float>(my + kPlace)) return false;  // PES's jump: a number that is not one goes on

  const uint32_t nth = me < kPlayers ? me % 11 : 0;
  const uint64_t run = Ask<uint64_t>(s, pes_fn_140A401C0, team + kTeamRuns + nth * kRunBytes, 0);
  const uint32_t end = At<uint32_t>(run + 8), start = At<uint32_t>(run + 4);
  if (end - start < uint32_t(uint64_t(Ask<float>(s, pes_fn_141E532D0) * kPes.run_seconds + 0.5f))) return false;
  if (Ask<uint8_t>(s, pes_fn_140A580A0, Ask<uint64_t>(s, pes_fn_140A489F0, Main(), me)) >= kPes.kinds_below) return false;

  const uint64_t goal = Ask<uint64_t>(s, pes_fn_140A76240, Ask<uint64_t>(s, pes_fn_140A48A10, Main(), me));
  const float bearing = Ask<float>(s, pes_fn_140439EF0, my + kPlace, goal);
  team = At<uint64_t>(ctx + kCtxTeam);
  if (kPes.against_our_way > std::abs(Ask<float>(s, pes_fn_14043A0A0, At<float>(team + kTeamHeadingNow), bearing))) return false;

  const float my_x = At<float>(my + kPlace);
  const float x = my_x - At<float>(goal), z = At<float>(my + kPlace + 8) - At<float>(goal + 8);
  if (kPes.goes_squared > z * z + x * x) return false;

  const uint64_t analysis = At<uint64_t>(At<uint64_t>(ctx) + kTeamsAnalysis);
  const float ball_x = At<float>(analysis + kAnalysisBall);
  const float ball_forward = ball_x * way;
  if (ball_forward > box_line - kPes.ball_short_of_box) return false;
  if (ball_forward > my_x * way) return false;
  if (kPes.ahead_of_ball > std::abs(my_x - ball_x)) return false;

  bool marked = false;
  if (Ask<bool>(s, pes_fn_140A41B30, team, 1, nth)) marked = !Ask<bool>(s, pes_fn_140A41B80, At<uint64_t>(ctx + kCtxTeam), 1, me);
  const bool told = Ask<bool>(s, pes_fn_140A63950, At<uint64_t>(ctx), At<uint32_t>(ctx + kCtxSide), kPes.instruction, uint32_t(255));
  if (!told && !marked) return true;
  return !Ask<bool>(s, pes_fn_140643A30, At<uint64_t>(ctx), At<uint32_t>(ctx + kCtxSide), me);
}

// 0x140676210: a man of two roles, not long after something of his began, running well against our way.
bool IsWideManGoingBack(PesState& s, uint64_t teams, uint32_t me) {
  constexpr uint64_t kFrameWide = 0x28;  // one push and 0x20
  const int side = int32_t(me) >= 11 && int32_t(me) < 22;
  const uint32_t nth = me < kPlayers ? me % 11 : 0;
  s.gpr[4] -= kFrameWide;
  const bool is = [&] {
    const uint64_t team = Ask<uint64_t>(s, pes_fn_140A48A30, Main(), side);
    const uint32_t role = At<uint32_t>(team + kTeamRole + nth * 4);
    if (role != 7 && role != 9) return false;  // OPEN which roles
    if (At<int32_t>(team + kTeamRanBack + nth * 4) == 0 || At<uint8_t>(team + nth + kTeamRanFlag) == 0) return false;
    const uint32_t since = At<uint32_t>(team + kTeamRanSince + nth * 4);
    if (since > uint32_t(uint64_t(Ask<float>(s, pes_fn_141E532D0) * kPes.wide_seconds + 0.5f))) return false;
    const uint64_t analysis = At<uint64_t>(teams + kTeamsAnalysis);
    const int8_t way = At<int8_t>(team + kTeamWay);
    const float box_line = At<float>(At<uint64_t>(Main() + kPitch) + kBoxLine);
    if (float(way) * At<float>(analysis + kAnalysisBall) > box_line * 0.5f) return false;
    const uint64_t my = Ask<uint64_t>(s, pes_fn_140A48A10, Main(), me);
    if (!Ask<bool>(s, pes_fn_140A4C720, At<float>(analysis + kAnalysisBall), At<float>(my + kPlace), uint8_t(way), kPes.wide_ahead_of_ball)) return false;
    if (std::abs(At<float>(my + kPlace + 8)) > std::abs(At<float>(analysis + kAnalysisBallAcross))) return false;
    const uint64_t goal = Ask<uint64_t>(s, pes_fn_140A76240, my);
    const float bearing = Ask<float>(s, pes_fn_140439EF0, my + kPlace, goal);
    if (kPes.wide_against_our_way > std::abs(Ask<float>(s, pes_fn_14043A0A0, bearing, At<float>(team + kTeamHeadingNow)))) return false;  // this one the other way round than above
    const float x = At<float>(my + kPlace) - At<float>(goal), z = At<float>(my + kPlace + 8) - At<float>(goal + 8);
    return !(1.0f > z * z + x * x);
  }();
  s.gpr[4] += kFrameWide;
  return is;
}

void AskWideGoingBack(PesState& s) {
  const uint64_t teams = s.gpr[1];
  const uint32_t me = uint32_t(s.gpr[2]);
  s.gpr[0] = IsWideManGoingBack(s, teams, me);
}

void AskGoingBack(PesState& s) {
  const uint64_t ctx = s.gpr[1], stack = s.gpr[4];
  const uint32_t me = uint32_t(s.gpr[2]);
  s.gpr[4] = stack - kFrame;
  const bool is = IsGoingBack(s, ctx, me);
  s.gpr[4] = stack;
  s.gpr[0] = is;
}

}  // namespace

PES_REPLACE_ANSWERS(14061B110, AskGoingBack, 1, {s.gpr[4] + 8, 0x18, true})
PES_REPLACE_ANSWERS(140676210, AskWideGoingBack, 1, {s.gpr[4] + 8, 0x20, true})
