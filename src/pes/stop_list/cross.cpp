// Men for the cross.
#include <cmath>

#include "rules.hpp"

namespace pes::stop_list {

// No when he may not go for a cross (0x1405A8290 and 0x1406940F0 both say no), his side is not about to cross, the cross is not open to him, or he is
// on a chance run of order kind 10. Then over when fewer men go for it than wanted (those with the order to, and the three first of PES's ranking who
// stand within the goal area's width and can take part), or when one with the order, not held for something else, waits on him; else no.
bool CrossNeedsMen(Match& match) {
  constexpr int kChance = 0x1E, kCenteringGet = 0x26, kKindThatStays = 10, kBestRanked = 3;
  if (!match.MayGoForACross() && !match.IsNamedForTheCross()) return false;
  if (!match.SideIsCrossing() || !match.CrossIsOpenToHim()) return false;
  const uint32_t man = match.Man(), number = match.Number();
  if (match.State(number) == kChance && match.OrderKind(number) == kKindThatStays) return false;
  const uint32_t first = uint32_t(match.Side()) * kTeamSize;
  uint8_t going = 0;
  for (uint32_t i = 0; i < kTeamSize; ++i) {
    if (match.State(i) == kCenteringGet) {
      ++going;
      continue;
    }
    const uint32_t player = first + i;
    const int rank = match.CrossRank(player);
    const Vec3 at = match.Position(player);
    if (rank < kBestRanked && match.ThePitch().goal_area_half_width > std::fabs(at.z) && match.CanTakePart(player)) ++going;
  }
  if (going < match.MenWantedForTheCross()) return true;
  for (uint32_t i = 0; i < kTeamSize; ++i) {
    const uint32_t player = first + i;
    if (player == man || match.State(i) != kCenteringGet) continue;
    uint32_t whom = 0xFF;
    if (!match.WaitsOn(player, &whom) && whom == man) return true;
  }
  return false;
}

}  // namespace pes::stop_list
