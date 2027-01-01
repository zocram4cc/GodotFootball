// Between PES's match and rules.hpp: 0x14062D350, asked by 0x1406315B0.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A48A10) X(141F9C3B0) X(14063FA70) X(140A4C720)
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
using namespace pes::cover_code;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

constexpr uint64_t kObjectTeams = 0x0, kObjectSide = 0x10;
constexpr uint64_t kAnalysisOfTeams = 0x18, kBallX = 0x2482C, kSideFigures = 0x38 /* three floats, 20 bytes a side */, kListForward = 141748,
                   kListBackward = 142236;
constexpr uint64_t kTeamForward = 0x254, kTeamCodes = 0x87D0 /* 8 bytes a man */, kTeamRoles = 0x4C00, kTeamByRole = 0xC48;
constexpr uint64_t kMainTeams = 0x270, kMainUnknown400 = 0x400, kOnPitch = 0x1748, kBodyX = 0x55C;

// The first of the side's list who is on the pitch and has code 1, other than `not_him`; kPlayers if none.
uint32_t FirstOfCodeOne(uint64_t list, int32_t side, uint64_t teams, uint64_t team, int64_t not_him) {
  for (int k = 0; k < kTeamSize; ++k) {
    const uint64_t entry = side < 2 ? list + (int64_t(side) * kTeamSize + k) * 8 : list;
    const int32_t him = At<int32_t>(entry);
    if (uint32_t(him) >= uint32_t(kPlayers) || !At<uint8_t>(teams + him + kOnPitch) || him == not_him) continue;
    if (At<uint32_t>(team + kTeamCodes + uint64_t(him % kTeamSize) * 8) == 1) return uint32_t(him);
  }
  return kPlayers;
}

// (object, his description, flag) -> his code, as it should now be
uint32_t Code(PesState& s, uint64_t object, uint64_t about, uint32_t flag) {
  const int32_t side = At<int32_t>(object + kObjectSide);
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), uint32_t(side));
  const int32_t row = At<int32_t>(about);
  const int64_t player = int64_t(int32_t(side * kTeamSize)) + row;
  const int8_t forward = At<int8_t>(team + kTeamForward);
  const uint64_t analysis = At<uint64_t>(At<uint64_t>(object + kObjectTeams) + kAnalysisOfTeams);
  uint32_t code = At<uint32_t>(team + kTeamCodes + int64_t(row) * 8);
  const uint64_t teams = At<uint64_t>(Main() + kMainTeams);

  if (CallFromPesFrame<bool>(s, pes_fn_141F9C3B0, At<uint64_t>(Main() + kMainUnknown400))) {
    uint8_t with_job = 0;
    for (int k = 0; k < kTeamSize; ++k) {
      const uint32_t idx = uint32_t(side * kTeamSize + k);
      if (idx < uint32_t(kPlayers) && At<uint8_t>(teams + idx + kOnPitch) && At<uint32_t>(team + kTeamRoles + 4 * k)) ++with_job;
    }
    const uint8_t a = CallFromPesFrame<uint8_t>(s, pes_fn_14063FA70, int64_t(side), teams, team + kTeamByRole, 0u);
    if (with_job <= a) return code;
    const uint8_t b = CallFromPesFrame<uint8_t>(s, pes_fn_14063FA70, uint32_t(At<int32_t>(object + kObjectSide)), teams, team + kTeamByRole, 1u);
    if (unsigned(with_job) <= unsigned(a) + b) return code;
  }

  const float fwd = float(forward);
  const float ball_x = At<float>(analysis + kBallX), ball = ball_x * fwd;
  const uint64_t figures = analysis + kSideFigures + int64_t(side) * 20;
  const float third = At<float>(figures + 8);
  const int stretch = BallStretch(ball_x, fwd, At<float>(figures), At<float>(figures + 4), third);
  if (code == 0 && stretch <= 1) code = 1;

  if (code == 1) {
    const uint64_t list = analysis + (forward > 0 ? kListForward : kListBackward);
    const uint32_t first = FirstOfCodeOne(list, side, teams, team, -1);
    if (first < uint32_t(kPlayers)) {
      const uint64_t man = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), first);
      if (At<float>(man + kBodyX) * fwd > ball) code = 0;
      if (int64_t(first) == player) {
        const uint32_t next = FirstOfCodeOne(list, At<int32_t>(object + kObjectSide), teams, team, player);
        if (next < uint32_t(kPlayers)) {
          const uint64_t other = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), next);
          const float x = At<float>(other + kBodyX) * fwd;
          if (x > ball && TooFarPast(x, ball)) code = 0;
        }
      }
    }
  }

  // PES multiplies the side's third figure by the direction twice over.
  const float line = fwd * (fwd * third);
  if (!CallFromPesFrame<bool>(s, pes_fn_140A4C720, line, At<float>(analysis + kBallX), uint32_t(uint8_t(forward)), LineMargin(flag != 0)))
    return 0;
  if (code == 2 && kNumbers.forward_part_below > fwd * At<float>(about + 4)) code = 1;
  return code;
}

void Ask(PesState& s) {
  constexpr uint64_t kBelow = 0xC8;  // eight registers and 0x88 bytes
  const uint64_t object = s.gpr[RCX], about = s.gpr[RDX];
  const uint32_t flag = uint32_t(s.gpr[R8]);
  s.gpr[RSP] -= kBelow;
  const uint32_t code = Code(s, object, about, flag);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = code;
}

}  // namespace

PES_REPLACE_ANSWERS(14062D350, Ask, 4)
