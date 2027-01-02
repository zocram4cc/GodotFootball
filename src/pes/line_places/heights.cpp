// What moves the lines before the men are placed (0x140687FB0, 0x1406855F0). The order of the sums is PES's: another one rounds differently.
#include <algorithm>
#include <cmath>

#include "../bands.hpp"
#include "places.hpp"

namespace pes::line_places {

float WhereTheMenAre(std::span<const float> men, float line) {
  float sum = 0;
  for (const float x : men) sum += std::abs(x - line) > kManCounts_m ? (x - line < 0 ? -1.0f : 1.0f) * kManCounts_m + line : x;
  return sum / float(men.size());
}

void StayWithTheMen(Lines& lines, float defenders_are, float ball_goes_to, bool by_hand) {
  Edges& back_line = lines.line[kDefenders];
  // Each pair in this order for PES's compares, minss and maxss: which of the two a NaN leaves.
  const float men = defenders_are - (by_hand ? kBehindTheMenByHand_m : kBehindTheMen_m);
  const float lowest = std::min(std::min(ball_goes_to - kBehindTheBall_m, men), kHighestLine_m);
  if (lowest < back_line.rear) return;
  const float up = std::abs(lowest - back_line.rear);
  for (Edges& line : lines.line) line.front += up, line.rear += up;
  back_line.rear = lowest;
}

void PushUp(Lines& lines, float back_line, float ball_x) {
  float& rear = lines.line[kDefenders].rear;
  rear = std::max(rear, std::min({back_line + kLineUp_m, kHighestLine_m, ball_x + kLineUpBeforeBall_m}));
}

void Deepen(Lines& lines, float back_line, float ball_x, float box, float half_length, float looks_away) {
  const float down = Rise(ball_x, {-box - kDeepFromBox_m, -box}) * Fall(looks_away, {kLooksAtGoal, kLooksAway}) * kDeepLine_m;
  const float to = !(back_line > -box) ? back_line - down * kInsideTheBoxShare : std::max(std::min(back_line - down, half_length), -box);
  float& rear = lines.line[kDefenders].rear;
  rear = std::min(rear, to);
}

}  // namespace pes::line_places
