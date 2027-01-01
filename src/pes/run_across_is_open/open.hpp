// Whether nobody on the way across the pitch towards where the ball is going is left free to stop him.
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::run_across_is_open {

inline constexpr uint32_t kPlayersCount = 22;

template <typename He>
bool IsTheWayAcrossOpen(He& he, const Numbers& n = kPes) {
  he.Look();
  const float z = he.PlaceAcross(n.ahead_s, n.rounding);
  const float apart = std::abs(he.HisZ() - z);
  if (!(apart <= n.near_across_m)) return false;
  if (std::abs(he.HisZ() - he.RecordZ()) > n.near_record_m) return false;
  const float box = he.BoxHalfWidth();
  if (!(apart <= n.very_near_m) && !(std::abs(z) <= box)) return false;
  he.LookAtHisSide();
  constexpr int kTeamSize = 11;
  for (int nth = 0; nth < kTeamSize; ++nth) {
    const uint32_t other = he.NthOfTheList(nth);
    if (other >= kPlayersCount) break;
    if (he.IsHimOrTheOtherEnd(other)) continue;
    if (!he.IsNotFarBehind(other, n.level_slack_m)) break;  // the list goes from the front
    const float dz = he.OtherZ() - z;
    const float its = 0 > dz ? -1.0f : 1.0f, mine = 0 > z - he.HisZ() ? -1.0f : 1.0f;
    if (its != mine || std::abs(dz) > n.beside_m) continue;
    if (std::abs(he.RecordZ()) > box) return false;
    if (he.UnknownOfHim(other, n.unknown_4)) continue;
    if (!he.SomebodyBeforeHim(other, n)) return false;
  }
  return true;
}

}  // namespace pes::run_across_is_open
