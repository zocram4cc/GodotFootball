// Between PES's match and end.hpp. 0x1406405C0: (teams, the men's groups, man, ball side only) -> whether.
#include <cstddef>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "end.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(1404567E0) X(140A79640)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::runs::Ranked;
using pes::shape::Main;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kBelow = 0x138;    // four registers and 0x118 bytes
constexpr uint64_t kMarksAt = 0x30;   // in that frame
constexpr uint64_t kMainMatch = 0x270, kOnPitch = 0x1748, kAnalysisOfMatchAi = 0x18, kAnalysisBall = 0x2482C, kTeamForward = 0x254,
                   kTeamHasTheBall = 0x255;
// In the groups record: eight bytes a man (id, place), with the ball and without; twenty bytes a group (count first).
constexpr uint64_t kWithoutBall = 3953, kWithBall = 3964, kGroups = 0x628, kGroupBytes = 20, kInLine = 0x3FB8, kAcrossPlace = 0x3AA4;

// The sorted list of the group the man is in, and whether he is its end.
bool AtAnEndNow(PesState& s, uint64_t groups, uint32_t man, int side, const pes::end_of_line::Group& group,
                bool ball_side_only, float side_of_ball) {
  const uint64_t marks = s.gpr[RSP] + kMarksAt;
  CallFromPesFrame(s, pes_fn_1404567E0, marks);
  Ranked* men = &At<Ranked>(marks);
  uint8_t* count = &At<uint8_t>(marks + 0xB0);
  for (int k = 0; k < 11; ++k) {
    if (At<int32_t>(groups + kInLine + 4 * k) == 0 || At<int32_t>(groups + kWithBall * 8 + 8 * k) != group.id) continue;
    const float across = At<float>(groups + kAcrossPlace + 12 * k);
    const uint32_t mate = uint32_t(side * 11 + k);
    if (mate > 21) continue;
    const int list = mate >= 11;
    men[count[list] + list * 11] = Ranked{mate, across};
    ++count[list];
  }
  CallFromPesFrame(s, pes_fn_140A79640, marks, 0);
  if (!ball_side_only) return pes::end_of_line::AtAnEndAsListed(group, false, 0.0f);  // sorted all the same
  if (side_of_ball > 0.0f) {
    const uint32_t last = uint32_t(count[side]) - 1;
    return men[last < 11 ? side * 11 + last : 0].player == man;
  }
  return men[side * 11].player == man;
}

void AtAnEnd(PesState& s) {
  const uint64_t teams = s.gpr[RCX], groups = s.gpr[RDX];
  const uint32_t man = uint32_t(s.gpr[R8]);
  const bool ball_side_only = uint8_t(s.gpr[R9]) != 0;
  bool end = false;
  s.gpr[RSP] -= kBelow;
  if (man <= 21 && At<uint8_t>(At<uint64_t>(Main() + kMainMatch) + kOnPitch + man) != 0) {
    const uint32_t k = man % 11;
    const int side = man >= 11;
    const int8_t forward = At<int8_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side) + kTeamForward);
    const bool has = At<uint8_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side) + kTeamHasTheBall) != 0;
    const uint64_t of_man = groups + ((has ? kWithBall : kWithoutBall) + k) * 8;
    pes::end_of_line::Group group;
    group.id = At<int32_t>(of_man);
    group.place = At<uint8_t>(of_man + 4);
    group.count = At<uint8_t>(groups + (kGroups + (has ? 3 : 0) + int64_t(group.id)) * kGroupBytes);
    const uint64_t ball = At<uint64_t>(teams + kAnalysisOfMatchAi) + kAnalysisBall;
    const float side_of_ball = ball_side_only ? float(forward) * At<float>(ball + 8) : 0.0f;
    // Only with the ball, and asked for the ball's side, does the sorted list decide.
    end = has ? AtAnEndNow(s, groups, man, side, group, ball_side_only, side_of_ball)
              : pes::end_of_line::AtAnEndAsListed(group, ball_side_only, side_of_ball);
  }
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = end;
}

}  // namespace

PES_REPLACE_ANSWERS(1406405C0, AtAnEnd, 1)
