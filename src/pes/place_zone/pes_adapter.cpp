// Between PES's match and zone.hpp. 0x140A510F0: (teams, side, place, zone it was in) -> zone.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "zone.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A513A0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::Main;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kBelow = 0x68;  // one register and 0x60 bytes
constexpr uint64_t kAnalysisOfMatchAi = 0x18, kLines = 0x3C, kLineBytes = 0x14, kFront = 0x0, kBack = 0x4, kTeamForward = 0x254,
                   kMainPitch = 0x2AA8, kPitchInnerWidth = 0x1C;

class Match final : public pes::place_zone::Match {
 public:
  Match(PesState& s, uint64_t teams, int side) : s_(s), teams_(teams), side_(side) {}
  float DividingLine() override { return CallFromPesFrame<float>(s_, pes_fn_140A513A0, teams_, side_); }

 private:
  PesState& s_;
  const uint64_t teams_;
  const int side_;
};

void ZoneOf(PesState& s) {
  const uint64_t teams = s.gpr[RCX], place = s.gpr[R8];
  const int32_t side = int32_t(s.gpr[RDX]), was = int32_t(s.gpr[R9]);
  const int other = uint32_t(side) <= 1 ? side == 0 : 0;
  s.gpr[RSP] -= kBelow;
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  const uint64_t analysis = At<uint64_t>(teams + kAnalysisOfMatchAi);
  const uint64_t theirs = analysis + kLines + int64_t(other) * kLineBytes, ours = analysis + kLines + int64_t(side) * kLineBytes;
  const pes::place_zone::Lines lines = {At<float>(theirs + kFront), At<float>(theirs + kBack), At<float>(ours + kBack),
                                        At<float>(At<uint64_t>(Main() + kMainPitch) + kPitchInnerWidth)};
  Match match(s, teams, side);
  const int32_t zone = pes::place_zone::ZoneOf(match, lines, At<int8_t>(team + kTeamForward), At<float>(place), At<float>(place + 8), was);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = uint32_t(zone);
}

}  // namespace

PES_REPLACE_ANSWERS(140A510F0, ZoneOf, 4)
