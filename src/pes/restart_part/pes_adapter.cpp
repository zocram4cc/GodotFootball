// PES's 0x1409F2620: (unused, the man's number, whether he stands beside) -> the part.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "parts.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A3C9B0) X(1423E7FD0) X(140A43180) X(140A44070) X(140A60F00)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using namespace pes::restart_part;

enum { RAX = 0, RDX = 2, RSP = 4, R8 = 8 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kMainRules = 0x270, kMainShow = 0x3B0 /* OPEN */;
constexpr uint64_t kRestart = 0x1554, kSilenced = 0x1775, kFirst = 0x173C, kSecondListed = 0x1740, kBySide = 0x14C8;
constexpr uint64_t kTeamStates = 0xA2A0, kTeamsNamed = 0x88D8;
// PES's own table by the restart, and one number beside it.
constexpr uint64_t kLeadPart = 0x1434A2724, kLeadPartBytes = 24, kSecondAtFive = 0x1434A27B4;

int Part(PesState& s, uint64_t man_at, uint8_t beside) {
  const uint64_t main = At<uint64_t>(kMatchMain);
  const uint64_t rules = At<uint64_t>(main + kMainRules);
  const int32_t number = At<int32_t>(man_at);
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, main, number >= 11 && number < 22 ? 1 : 0);
  const int32_t restart = At<int32_t>(rules + kRestart);
  const uint64_t show = At<uint64_t>(At<uint64_t>(kMatchMain) + kMainShow);
  if (restart == 1) {
    const uint8_t by = At<uint8_t>(rules + kSilenced);
    if (by != 0 && by != kHalted) return kNone;
  }
  const uint32_t first = At<uint32_t>(rules + kFirst);
  const uint32_t man = At<uint32_t>(man_at);
  const auto by_his_side = [&] { return At<int32_t>(rules + kBySide + (int32_t(man) >= 11 && int32_t(man) < 22 ? 4 : 0)); };

  int part = beside ? kBeside : kNone;
  if (first == man)
    part = restart == 1 ? (by_his_side() != 0 ? kFirstAtOne : kSecond)
                        : At<int32_t>(kLeadPart + kLeadPartBytes * uint64_t(int64_t(restart - 1)));
  if (restart == 1) {
    if (first != man) part = At<uint32_t>(rules + kSecondListed) == man && by_his_side() == 1 ? kSecond : kOther;
  } else if (restart == 4) {
    const int slot = man <= 21 ? int(man % 11) : -1;
    if (slot >= 0 && At<uint32_t>(team + kTeamStates + 4 * slot) == kActionAtFour && At<uint32_t>(team + kTeamsNamed) != man)
      part = kPartAtFour;
  } else if (restart == 5) {
    if (At<uint32_t>(rules + kSecondListed) == man)
      part = At<int32_t>(kSecondAtFive);
    else if (CallFromPesFrame<bool>(s, pes_fn_140A3C9B0, rules, man))
      part = kPartAtFive;
  }
  if (show != 0 && CallFromPesFrame<bool>(s, pes_fn_1423E7FD0, show) &&
      CallFromPesFrame<bool>(s, pes_fn_140A43180, show, At<uint32_t>(man_at)) &&
      CallFromPesFrame<int32_t>(s, pes_fn_140A60F00, CallFromPesFrame<uint64_t>(s, pes_fn_140A44070, show)) == 0)
    return At<uint32_t>(rules + kFirst) == At<uint32_t>(man_at) ? kLeadAlone : kOther;
  return part;
}

void RestartPart(PesState& s) {
  const uint64_t man_at = s.gpr[RDX];
  const uint8_t beside = uint8_t(s.gpr[R8]);
  s.gpr[RSP] -= 0x38;
  const int part = Part(s, man_at, beside);
  s.gpr[RSP] += 0x38;
  s.gpr[RAX] = uint32_t(part);
}

}  // namespace

PES_REPLACE_ANSWERS(1409F2620, RestartPart, 4)
