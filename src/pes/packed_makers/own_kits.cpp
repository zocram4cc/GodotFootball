// Where the 4chan Cup's own piece of the program asks for the kit's name, and where the two teams and their kits stand.
#include "own_kits.hpp"

#include "../pes_call.hpp"
#include "../pes_replace.hpp"

namespace {

using pes::At;
using namespace pes::own_kits;

enum { RCX = 1, R8 = 8, R11 = 11 };

struct Worn { uint32_t team; uint8_t kit; };
uint32_t TeamOf(uint32_t key) { return key >> 14 & 0x1FFFF; }  // a team's number in PES's key of it

// The teams while their kits are chosen, or those of the match.
void TeamsAndKits(Worn (&worn)[2]) {
  constexpr uint64_t kChoosing = 0x1436F5180, kChosenTeams = 0x10, kChosenKits = 0x18, kChosenKitStride = 8;
  constexpr uint64_t kData = 0x143705E10, kDataTeams = 0x50, kTeams = 0x35960, kTeamKey = 0x138, kTeamStride = 0x690, kKit = 0x120;
  const bool choosing = At<uint64_t>(kChoosing + 8) != 0;
  const uint64_t teams = choosing ? 0 : At<uint64_t>(At<uint64_t>(kData) + kDataTeams) + kTeams;
  for (uint64_t side = 0; side < 2; ++side)
    worn[side] = choosing ? Worn{TeamOf(At<uint32_t>(kChoosing + kChosenTeams + 4 * side)), At<uint8_t>(kChoosing + kChosenKits + kChosenKitStride * side)}
                          : Worn{TeamOf(At<uint32_t>(teams + kTeamKey + kTeamStride * side)), At<uint8_t>(teams + kKit + 4 * side)};
}

// (rcx: the pattern, r11: what it becomes, r8: the file's name) r8 is left at the name's end where it was changed, as 0x14252E700 goes on from there.
void NameOwnKit(PesState& s) {
  const char* const pattern = reinterpret_cast<const char*>(s.gpr[RCX]);
  char* const text = reinterpret_cast<char*>(s.gpr[R8]);
  const int64_t team = TeamNamed(text, pattern);
  if (team < 0) return;
  Worn worn[2];
  TeamsAndKits(worn);
  for (const Worn& side : worn) {
    if (side.team != uint32_t(team)) continue;
    if (side.kit < kKits) s.gpr[R8] = reinterpret_cast<uint64_t>(Rename(text, std::strlen(pattern), reinterpret_cast<const char*>(s.gpr[R11]), side.team, side.kit));
    return;
  }
}

}  // namespace

PES_REPLACE_MISSING(14252E758, NameOwnKit)
