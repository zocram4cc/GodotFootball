// The goalkeeper's thought of carrying the ball out (PES's rules). No address of PES's here; `Keeper` is the man as pes_adapter.cpp shows him.
#pragma once

namespace pes::carrier_keeper_carry {

struct Numbers {
  float beyond_the_box_line_m = 10;  // only this far behind the line of the box, seen from the middle
  float from_goal_at_most_m = 30;
  int ways = 32;                     // PES ranks so many directions
  float worst_rank_value = 60;       // one above this is no way
  float room_least_m = 15;
  float step_m = 3;                  // the spot looked at, so far that way
  float opponents_within_m = 10;     // none of theirs so near the spot, ...
  int mates_at_most = 1;             // ... and at most so many of his own
};

inline constexpr Numbers kPes;

// Out of his box the first good way: room that way, no opponent near the spot ahead and hardly a mate.
template <class Keeper>
void ThinkOfCarryingItOut(Keeper& he, const Numbers& n = kPes) {
  he.NoteTheThought();
  if (!he.IsDeepEnough(n) || !he.IsNearEnoughHisGoal(n)) return;
  he.RankTheWays();
  for (int way = 0; way < n.ways; ++way) {
    if (he.RankValue(way) > n.worst_rank_value || !he.HasRoomThatWay(way, n)) continue;
    he.StepThatWay(way, n);
    const int theirs = he.OpponentsAtTheSpot(n), mine = he.MatesAtTheSpot(n);
    if (theirs != 0 || mine > n.mates_at_most) continue;
    if (!(0 > he.Bearing(way))) he.Carry(he.Bearing(way));  // a NaN is carried, as in PES
    return;
  }
}

}  // namespace pes::carrier_keeper_carry
