// Between PES's match and its own placing of a man: 0x140926EF0.
#include <cmath>
#include <cstring>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"

#define PES_FUNCTIONS(X) X(140927AB0) X(140929610) X(140A76240) X(1409232C0) X(14092E7E0) X(14092F5B0) X(14092F320)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using pes::At;
using pes::CallFromPesFrame;

constexpr uint64_t kFrame = 0x58;  // PES's own stack below the return address: three pushes and 0x40
constexpr uint64_t kManPlayer = 0x18, kManTeams = 0x7E0, kManPos = 0x624, kManWatched = 0xC8, kManPlaceAim = 0xACA0, kManOut = 0xACAC, kManStands = 0xC76D;
constexpr uint64_t kMatchState = 0x116C, kMatchKind = 0x1554, kMatchMan = 0x1558, kMatchSpotX = 0x1564, kMatchTakerNow = 0x173C;  // INF, the names
constexpr uint64_t kTeamActions = 0xA2A0, kTeamRuns = 0x26C, kTeamWay = 0x254;
constexpr float kAhead = 4;  // m

void Face(PesState& s, uint64_t man, uint64_t match, uint64_t team, uint64_t out) {
  const int32_t player = At<int32_t>(man + kManPlayer);
  const int side = player >= 11 && player < 22;
  if (At<int32_t>(match + kMatchMan) != side) return;
  CallFromPesFrame(s, pes_fn_140927AB0, At<uint64_t>(man + kManTeams), team, match, uint32_t(player));
  float returned;  // what 0x140927AB0 leaves in xmm0 is the next call's fourth argument
  std::memcpy(&returned, &s.xmm[0][0], sizeof(returned));

  const uint32_t who = At<uint32_t>(man + kManPlayer);
  const uint32_t nth = who < kPlayers ? who % 11 : 0;
  uint64_t aim = man + kManPlaceAim;
  if (At<int32_t>(match + kMatchKind) == 4 && nth < 11 && At<int32_t>(team + kTeamActions + nth * 4) == 54) aim = team + kTeamRuns + uint64_t(nth) * 64;
  const uint64_t pos = man + kManPos;
  CallFromPesFrame(s, pes_fn_140929610, pos, man + kManOut, aim, returned, At<uint64_t>(man + kManTeams), who);

  float heading = -1.0f;
  uint32_t anybody = 255;
  if (At<int32_t>(match + kMatchState) == 3 || CallFromPesFrame<bool>(s, pes_fn_140A53F90, At<uint64_t>(man + kManTeams), AddressOf(anybody))) {
    if (CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, At<uint64_t>(man + kManTeams), 0) != At<uint32_t>(man + kManPlayer)) {
      const float way = float(At<int8_t>(team + kTeamWay));
      const uint64_t goes = CallFromPesFrame<uint64_t>(s, pes_fn_140A76240, man + kManWatched);
      if (way * At<float>(goes) > way * At<float>(pos) + kAhead) {  // PES's jbe at 0x140927048
        aim = man + kManPlaceAim;
        float bearing = 0;
        heading = At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140439E50, AddressOf(bearing), pos, aim));
      }
    }
  }
  if (At<int32_t>(match + kMatchState) == 2 && At<int32_t>(match + kMatchKind) == 2 && At<int32_t>(match + kMatchTakerNow) == At<int32_t>(man + kManPlayer)) {
    heading = At<float>(match + kMatchSpotX) > 0 ? 180.0f : 0.0f;  // 0 for a spot that is not a number (0x14092708D)
  }
  CallFromPesFrame(s, pes_fn_1409232C0, man, pos, heading);
  CallFromPesFrame(s, pes_fn_14092E7E0, man, uint8_t(1));
  CallFromPesFrame(s, pes_fn_14092F5B0, man, out, uint8_t(At<uint8_t>(man + kManStands) == 0));
  CallFromPesFrame(s, pes_fn_14092F320, man, out);
}

void RunRestartFacing(PesState& s) {
  const uint64_t man = s.gpr[1], match = s.gpr[2], team = s.gpr[8], out = s.gpr[9], stack = s.gpr[4];
  if (!match || !team) return;
  s.gpr[4] = stack - kFrame;
  Face(s, man, match, team, out);
  s.gpr[4] = stack;
}

}  // namespace

PES_REPLACE_ORDERS(140926EF0, RunRestartFacing)
