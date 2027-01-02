// PES's 0x140927AB0: (unused, the team, the rules, a man) -> the frames he waits.
#include <bit>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "delay.hpp"

#define PES_FUNCTIONS(X) X(141F9C3B0) X(1408E1C50) X(140A3C9B0) X(141E532D0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using namespace pes::restart_walk;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kMainShow = 0x400 /* OPEN */;
constexpr uint64_t kSilenced = 0x1775, kListed = 0x173C, kRestart = 0x1554, kRestartSide = 0x1558;
constexpr uint64_t kRoles = 0x4C00, kLineKinds = 0x87D0, kTeamStates = 0xA2A0, kNamed = 0x89D4, kNamedToo = 0x89D8;
constexpr uint32_t kRunAtTwo = 0x23, kRunAtFour = 0x6D, kNoKeeper = 255;

float Waits(PesState& s, uint64_t team, uint64_t rules, uint32_t man) {
  const uint64_t show = At<uint64_t>(At<uint64_t>(kMatchMain) + kMainShow);
  float frames = kNever;
  if (CallFromPesFrame<bool>(s, pes_fn_141F9C3B0, show) && CallFromPesFrame<uint32_t>(s, pes_fn_1408E1C50, show) != 0) return frames;
  const int slot = man <= 21 ? int(man % 11) : 0;
  const auto after = [&](float seconds) { return CallFromPesFrame<float>(s, pes_fn_141E532D0) * seconds; };
  bool asked = At<uint8_t>(rules + kSilenced) == 0 && At<uint32_t>(rules + kListed) != man && At<uint32_t>(rules + kListed + 4) != man &&
               !CallFromPesFrame<bool>(s, pes_fn_140A3C9B0, rules, man);
  if (asked) {
    uint32_t keeper = kNoKeeper;
    for (int k = 0; k < 11; ++k)
      if (At<int32_t>(team + kRoles + 4 * k) == 0) {
        keeper = uint32_t(k);
        break;
      }
    asked = keeper != uint32_t(slot);
  }
  if (asked) {
    const int role = At<int32_t>(team + kRoles + 4 * slot);
    const int line = At<int32_t>(team + kLineKinds + 8 * slot);
    const int side = int32_t(man) >= 11 && int32_t(man) < 22 ? 1 : 0;
    const int32_t restart = At<int32_t>(rules + kRestart);
    const bool takers = At<int32_t>(rules + kRestartSide) == side;
    const auto told = [&](uint32_t what) { return At<uint32_t>(team + kTeamStates + 4 * slot) == what; };
    if (restart == 2) {
      frames = after(AtRestartTwo(takers, takers && told(kRunAtTwo), line));
    } else if (restart == 3 || restart == 5) {
      if (takers && role == 2) static_cast<void>(after(0.0f));  // PES asks the frames twice here
      frames = after(AtDeadBall(takers, role, line));
    } else if (restart == 4) {
      frames = after(AtRestartFour(told(kRunAtFour)));
    }
  }
  if (At<int32_t>(team + kNamed) == slot || At<int32_t>(team + kNamedToo) == slot) frames *= kLonger;
  return frames;
}

void RestartDelay(PesState& s) {
  const uint64_t team = s.gpr[RDX], rules = s.gpr[R8];
  const uint32_t man = uint32_t(s.gpr[R9]);
  s.gpr[RSP] -= 0x38;
  const float frames = Waits(s, team, rules, man);
  s.gpr[RSP] += 0x38;
  s.xmm[0][0] = std::bit_cast<uint32_t>(frames);
  s.xmm[0][1] = 0;
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(140927AB0, RestartDelay)
