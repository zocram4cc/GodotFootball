// Between PES's match and lane.hpp: 0x140596470(match ai, player, spot).
#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "lane.hpp"

#define PES_FUNCTIONS(X) X(140A63950) X(140A48A30)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::own_lane;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kTeamDirection = 0x254;
constexpr uint64_t kTeamPlaces = 0x46EC, kPlaceBytes = 12;  // of the shape, by number: the first float is across (INF)

bool SpotIsHis(PesState& s, uint64_t teams, uint32_t player, uint64_t spot) {
  const int side = (int(player) >= 11 && int(player) < 22) ? 1 : 0;
  if (!CallFromPesFrame<bool>(s, pes_fn_140A63950, teams, side, kPes.told, player)) return true;
  const uint32_t number = player <= 21 ? player % 11 : 0;
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  const uint64_t again = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  const float place = At<float>(team + kTeamPlaces + uint64_t(number) * kPlaceBytes);
  return IsInHisLane(place, float(At<int8_t>(again + kTeamDirection)), At<float>(spot + 8));
}

void KeepsHisLane(PesState& s) {
  const uint64_t teams = s.gpr[RCX], spot = s.gpr[R8];
  const uint32_t player = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] -= 0x28;  // PES's stack at its calls
  const bool answer = SpotIsHis(s, teams, player, spot);
  s.gpr[RSP] += 0x28;
  s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | uint64_t(answer);
}

}  // namespace

PES_REPLACE_ANSWERS(140596470, KeepsHisLane, 1, {s.gpr[R8], 12})
