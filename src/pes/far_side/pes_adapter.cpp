// Between PES's match and numbers.hpp: 0x1405A0A70.
#include <cmath>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X) X(140A489D0) X(140A64030) X(140A76240) X(140439F90) X(14043A0A0) X(140A4C9A0) X(140A4C720)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::far_side;
using pes::At;
using pes::CallFromPesFrame;

constexpr uint64_t kFrame = 0x98;  // PES's own stack below the return address: three pushes and 0x80
constexpr uint64_t kPlace = 0x55C, kTeamActions = 0xA2A0, kTeamHeadingNow = 0x250, kTeamWay = 0x254, kPitch = 0x2AA8, kBoxLine = 0x18;
constexpr uint64_t kAnalysisBallAcross = 0x24834;

template <typename Result = void, typename... Arguments>
Result Ask(PesState& s, void (*function)(PesState&), Arguments... arguments) {
  return CallFromPesFrame<Result>(s, function, arguments...);
}

// Do he and the place he makes for turn to opposite sides of the team's heading? (Then PES takes 3 m off the width asked.)
float WidthOff(PesState& s, uint64_t teams, uint32_t me, uint64_t team, uint64_t my, int8_t way) {
  const uint64_t motion = Ask<uint64_t>(s, pes_fn_140A48A10, Main(), me);
  const uint64_t goes = Ask<uint64_t>(s, pes_fn_140A76240, motion);
  const float to_goes = Ask<float>(s, pes_fn_140439EF0, my + kPlace, goes);
  const uint64_t analysis = At<uint64_t>(teams + kTeamsAnalysis);
  const float heading = At<float>(team + kTeamHeadingNow);
  const float other = Ask<float>(s, pes_fn_140439F90, analysis, uint8_t(way), me);
  const bool first = !(0 > Ask<float>(s, pes_fn_14043A0A0, heading, to_goes));
  const bool second = !(0 > Ask<float>(s, pes_fn_14043A0A0, heading, other));
  return first == second ? kPes.turns_apart_bonus : 0.0f;
}

bool IsFarSide(PesState& s, uint64_t teams, uint32_t me) {
  const int side = me >= 11 && me < 22;
  const uint64_t asked = Ask<uint64_t>(s, pes_fn_140A489D0, Main(), side);
  const uint64_t team = Ask<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  const uint64_t my = Ask<uint64_t>(s, pes_fn_140A48A10, Main(), me);
  const uint64_t analysis = At<uint64_t>(teams + kTeamsAnalysis);
  if (!Ask<bool>(s, pes_fn_140A64030, me, kPes.question, asked, team)) return false;
  const int8_t way = At<int8_t>(team + kTeamWay);
  const float forward = float(way) * At<float>(my + kPlace);
  if (0 > forward) return false;
  const uint64_t pitch = At<uint64_t>(Main() + kPitch);
  if (forward > At<float>(pitch + kBoxLine) - kPes.short_of_the_box) return false;

  float off = 0;
  const uint32_t nth = me < kPlayers ? me % 11 : 0;
  if (At<int32_t>(team + kTeamActions + nth * 4) == kPes.action) off = WidthOff(s, teams, me, team, my, way);

  const float z = At<float>(my + kPlace + 8);
  if (kPes.from_the_middle > std::abs(z)) return false;
  if (off + kPes.from_the_ball > std::abs(At<float>(analysis + kAnalysisBallAcross) - z)) return false;
  if (!Ask<bool>(s, pes_fn_140A4C9A0, teams, me, kPes.ball_behind)) return false;
  return Ask<bool>(s, pes_fn_140A4C720, At<float>(analysis + kAnalysisBall), At<float>(my + kPlace), uint8_t(way), kPes.ahead_of_ball);
}

void AskFarSide(PesState& s) {
  const uint64_t teams = s.gpr[1], stack = s.gpr[4];
  const uint32_t me = uint32_t(s.gpr[2]);
  s.gpr[4] = stack - kFrame;
  const bool is = IsFarSide(s, teams, me);
  s.gpr[4] = stack;
  s.gpr[0] = is;
}

}  // namespace

PES_REPLACE_ANSWERS(1405A0A70, AskFarSide, 1, {s.gpr[4] + 8, 0x20, true})
