// The question about the spot 5 m past a side's line, level with the man (0x1405A2F40). OPEN: what the line (0x140599D90) and the question
// (0x1405A3080) are.
#pragma once
#include <cmath>

#include "numbers.hpp"

namespace pes::line_spot {

// World: LineX(), HisZ(), LooksUpHisTeam(), MovesPastTheLine(spot, metres), HalfLength(), Asks(spot).
template <typename World, typename Spot>
bool AsksAboutTheSpot(World& he, Spot& spot, const Numbers& n = {}) {
  const float line = he.LineX();
  const float z = he.HisZ();
  spot = {line, 0.0f, z};
  he.MovesPastTheLine(spot, n.past_line_m);
  const float farthest = he.HalfLength() - n.short_of_goal_line_m;
  if (std::fabs(spot.x) > farthest) spot.x = farthest * (0.0f <= spot.x ? 1.0f : -1.0f);  // not a number stays
  return he.Asks(spot);
}

}  // namespace pes::line_spot
