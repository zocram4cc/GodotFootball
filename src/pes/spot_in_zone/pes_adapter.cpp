// Between PES's match and spot.hpp: 0x140619F30(asked, player, zone, out).
#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "spot.hpp"

#define PES_FUNCTIONS(X) X(140A48A10)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::spot_in_zone;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kAskContext = 0x00, kAskTeam = 0x08, kContextAnalysis = 0x18, kAnalysisBallAcross = 0x24834, kTeamDirection = 0x254;
constexpr uint64_t kMainField = 0x2AA8, kFieldGoalArea = 0x14, kFieldBoxLine = 0x18, kBodyUp = 0x55C;

// The zone as PES has it: its middle (a vector), then its size up and across.
Zone ZoneAt(uint64_t at) { return {At<float>(at), At<float>(at + 8), At<float>(at + 0x0C), At<float>(at + 0x10)}; }

bool Find(PesState& s, uint64_t asked, uint32_t player, uint64_t zone_at, uint64_t out) {
  const float direction = float(At<int8_t>(At<uint64_t>(asked + kAskTeam) + kTeamDirection));
  const uint64_t field = At<uint64_t>(Main() + kMainField);
  const float box_line = At<float>(field + kFieldBoxLine), goal_area = At<float>(field + kFieldGoalArea);
  const Zone zone = ZoneAt(zone_at);
  At<Vec3>(out) = At<Vec3>(zone_at);
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), player);
  const uint64_t analysis = At<uint64_t>(At<uint64_t>(asked + kAskContext) + kContextAnalysis);
  return Fit(zone, direction, At<float>(body + kBodyUp), At<float>(analysis + kAnalysisBallAcross), box_line, goal_area, At<float>(out), At<float>(out + 8));
}

void FindsTheSpot(PesState& s) {
  const uint64_t asked = s.gpr[RCX], zone = s.gpr[R8], out = s.gpr[R9];
  const uint32_t player = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] -= 0x88;
  const bool answer = Find(s, asked, player, zone, out);
  s.gpr[RSP] += 0x88;
  s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | uint64_t(answer);
}

}  // namespace

PES_REPLACE_ANSWERS(140619F30, FindsTheSpot, 1, {s.gpr[R9], 12})
