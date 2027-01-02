// May he go level beside the side's man of the moment (0x140615770)? The mate (0x140A63020) is behind him or level, near across and along,
// he sees him, the mate heads forward, nothing is in the way; and either PES's question 0x140A63950 says no, or he is near the z noted for him.
#pragma once
#include <cmath>

#include "numbers.hpp"

namespace pes::level_with_mate {

// World: see pes_adapter.cpp, one question each.
template <typename World>
bool MayGoLevel(World& he, const Numbers& n = {}) {
  const int mate = he.Mate();
  if (static_cast<unsigned>(mate) > 21) return false;
  // The senses of these are PES's jumps': they decide which way a number that is not one goes.
  if (he.ListedFigure(mate) > n.mate_listed_m2) return false;
  he.LooksAtBoth(mate);
  const float forward = he.Forward();
  const float mine = he.MyX() * forward;
  if (he.MateX() * forward > mine) return false;
  if (mine > he.BoxLine() + n.past_box_line_m) return false;
  if (std::fabs(he.MyZ() - he.MateZ()) > n.apart_across_m) return false;
  if (std::fabs(he.MyZ()) > n.from_middle_m) return false;
  if (std::fabs(he.MyX() - he.MateX()) > n.apart_along_m) return false;
  if (!he.SeesTheMate(n)) return false;
  if (he.Figure(mate, he.Me()) > n.figure_at_most) return false;
  if (std::fabs(he.TurnedFromHeading()) > n.mate_turned_deg) return false;
  if (he.IsSomethingInTheLane(mate, n)) return false;
  if (!he.PassesTheMarginTest(n.offside_margin_m)) return false;
  const int other = he.OtherMan();
  if (static_cast<unsigned>(other) > 21) return false;
  if (he.Figure(he.Me(), other) > n.other_figure_at_most) return false;
  if (!he.AsksAboutTen(n.asked_ten)) return true;
  return !(std::fabs(he.NotedZ() - he.MyZ()) > n.near_his_mark_m);
}

}  // namespace pes::level_with_mate
