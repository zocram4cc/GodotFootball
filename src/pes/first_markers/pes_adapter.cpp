// PES's 0x140A41CC0: (unused, the match's AI, a man) -> yes or no. The list it sorts lies on PES's stack, as its sort takes it.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../runs/memory.hpp"
#include "first.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A63950) X(140A79640)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using namespace pes::first_markers;

enum { RAX = 0, RDX = 2, RSP = 4, R8 = 8 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kMainRules = 0x270, kOnPitch = 0x1748, kRulesState = 0x1554, kRulesCount = 0x1486;
constexpr uint64_t kAllOfThem = 0xB8A2 /* OPEN */, kLevel = 0xB8A4, kTeamC48 = 0xC48, kPlaces = 0x3A9C, kTeamsMan = 0x3EF8, kRoles = 0x3F8C,
                   kLineKind = 0x7B88;
constexpr uint64_t kListAt = 0x60, kCounts = 0xB0;

bool IsFirst(PesState& s, uint64_t match_ai, uint32_t man) {
  const int side = int32_t(man) >= 11 && int32_t(man) < 22 ? 1 : 0;
  const auto block = [&] { return CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, At<uint64_t>(kMatchMain), side); };
  uint8_t few = ByLevel(At<int32_t>(block() + kLevel));
  const uint64_t rules = At<uint64_t>(At<uint64_t>(kMatchMain) + kMainRules);
  const uint64_t team = block();
  if (At<uint8_t>(team + kAllOfThem) != 0) {
    few = 3;
  } else if (At<int32_t>(rules + kRulesState) == 5 && At<uint8_t>(rules + kRulesCount) >= 6 && few >= 1) {
    few = 1;
  }
  uint8_t on = 0;
  for (int k = 0; k < 11; ++k) {
    const uint64_t player = uint64_t(side * 11 + k);
    if (player <= 21 && At<uint8_t>(At<uint64_t>(At<uint64_t>(kMatchMain) + kMainRules) + kOnPitch + player) != 0) ++on;
  }
  const uint8_t spare = uint8_t(on - kSpared);
  if (int(few) > int(int8_t(spare))) few = spare;
  if (few == 0) return false;
  const uint64_t c48 = block() + kTeamC48;
  const int slot = man <= 21 ? int(man % 11) : 0;
  const auto named = [&](uint32_t who) { return CallFromPesFrame<bool>(s, pes_fn_140A63950, match_ai, side, kAskedByCoach, who); };
  if (At<uint8_t>(team + kAllOfThem) == 0 && !named(man) && At<int32_t>(c48 + kLineKind + 8 * slot) != kLineOfTwo) return false;

  const uint64_t list = s.gpr[RSP] + kListAt;
  for (int k = 0; k < 22; ++k) At<uint64_t>(list + 8 * k) = 0xFF;
  At<uint8_t>(list + kCounts) = At<uint8_t>(list + kCounts + 1) = 0;
  for (int k = 0; k < 22; ++k) At<uint8_t>(list + pes::runs::kRanksOfMen + k) = 0x0A;
  uint8_t names = 0;
  for (int k = 0; k < 11; ++k) {
    const int player = side * 11 + k;
    if (player > 21 || At<uint8_t>(rules + kOnPitch + player) == 0) continue;
    const bool asked = named(uint32_t(player));
    if (At<uint8_t>(team + kAllOfThem) == 0 && !asked && At<int32_t>(c48 + kLineKind + 8 * k) != kLineOfTwo) continue;
    if (asked) ++names;
    float measure = At<float>(c48 + kPlaces + 12 * k) + RoleAdds(At<int32_t>(c48 + kRoles + 4 * k));
    if (At<int32_t>(c48 + kTeamsMan) == player || asked) measure += kNamed;
    const int group = player >= 11 ? 1 : 0;
    const uint8_t count = At<uint8_t>(list + kCounts + group);
    At<pes::runs::Ranked>(list + 8 * (group * 11 + count)) = {uint32_t(player), measure};
    At<uint8_t>(list + kCounts + group) = uint8_t(count + 1);
  }
  CallFromPesFrame(s, pes_fn_140A79640, list, 1);
  if (few < names) few = names;
  const uint8_t rank = man <= 21 ? At<uint8_t>(list + pes::runs::kRanksOfMen + man) : 0;
  return rank < few;
}

void IsOneOfTheFirst(PesState& s) {
  const uint64_t match_ai = s.gpr[RDX];
  const uint32_t man = uint32_t(s.gpr[R8]);
  s.gpr[RSP] -= 0x1D8;
  const bool yes = IsFirst(s, match_ai, man);
  s.gpr[RSP] += 0x1D8;
  s.gpr[RAX] = yes;
}

}  // namespace

PES_REPLACE_ANSWERS(140A41CC0, IsOneOfTheFirst, 1)
