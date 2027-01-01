// May this man and the partner the side keeps for him make their move (PES 0x140633350; asked by 0x140633940)? For most kinds the
// partner must not be far past the line, and no other free mate may stand in the way behind him.
#pragma once

#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::partner_way {

inline bool IsBusy(int motion) {
  return motion == kNumbers.busy_17 || motion == kNumbers.busy_20 || motion == kNumbers.busy_80 || motion == kNumbers.busy_82 ||
         motion == kNumbers.busy_87;
}

template <class Move>
bool NobodyInTheWay(Move& move, float line) {
  move.LookAtTheMates();
  const float across = std::fabs(line - move.PartnerX()) + kNumbers.across_margin;
  for (int k = 0; k < kNumbers.team; ++k) {
    const uint32_t man = move.Mate(k);
    if (man > 21 || !move.IsOnThePitch(man) || move.IsOneOfTheThree(man) || !move.IsFree(k)) continue;
    if (IsBusy(move.Motion(man))) continue;
    if (move.StandsInTheWay(man, across)) return false;
  }
  return true;
}

template <class Move>
bool IsClear(Move& move, int mode) {
  if (!move.FindsThePartner()) return false;
  if (move.TeamState(kNumbers.state_13, kNumbers.anyone)) return false;
  const bool by_flag = mode == kNumbers.mode_1 || (mode > kNumbers.mode_2 && mode <= kNumbers.mode_4);
  if (!by_flag && mode > kNumbers.mode_4 && mode <= kNumbers.mode_6) return false;
  if (move.TeamState(kNumbers.state_14, move.Partner())) return true;
  if (by_flag) return move.HasTheFlag();
  if (kNumbers.near_squared > move.FromThePointSquared()) return false;
  if (move.HasTheFlag()) return true;
  move.LookAtThePartner();
  const float line = move.Line();
  if (!move.IsAhead(line, move.PartnerX(), kNumbers.line_margin)) return true;
  if (move.Direction() * move.PartnerX() > move.Direction() * line + kNumbers.beyond_line) return false;
  if (move.IsAhead(move.PointX(), move.PartnerX(), kNumbers.point_margin)) return false;
  return NobodyInTheWay(move, line);
}

}  // namespace pes::partner_way
