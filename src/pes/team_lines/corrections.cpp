// What moves the lines of the team without the ball once they stand: a covering man, and a midfield that is not back yet (0x1405F4F50, 0x1405EFBD0).
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>

#include "../bands.hpp"
#include "lines.hpp"

namespace pes::team_lines {

void DropWithTheCoveringMan(Lines& lines, std::span<const CoveringMan> covering, float back_line_now, const Pitch& pitch, const Tuning& tuning) {
  float deepest = kNobodyCovers_m;
  CoveringMan::Of who = CoveringMan::kForward;
  for (const CoveringMan& man : covering)
    if (const float goes_to = std::max(man.x, man.covers_x); goes_to < deepest) deepest = goes_to, who = man.line;
  if (who == CoveringMan::kForward) return;

  float& rear = who == CoveringMan::kDefender ? lines.defenders.rear : lines.midfielders.rear;
  if (deepest >= rear) return;
  const float most = who == CoveringMan::kDefender ? kCoverDrop_m : std::abs(rear - back_line_now) / tuning.cover_drop_divisor;
  const float before = rear;
  rear = std::max(-pitch.goal_area, std::abs(before - deepest) >= most ? before - most : deepest);
  if (who == CoveringMan::kMidfielder) return;
  const float dropped = std::abs(rear - before);
  lines.midfielders.rear -= dropped;
  lines.defenders.front -= dropped;
}

float MidfieldersBack(std::span<const float> midfielders, float rear) {
  std::array<float, kMidfieldersCounted + 1> highest{};
  for (const float x : midfielders) {
    highest.back() = x > rear ? Fall(std::abs(x - rear), {kBack_m, kStillUp_m}) * kBackScore : kBackScore;
    std::sort(highest.begin(), highest.end(), std::greater<>());
  }
  float sum = 0;
  for (int i = 0; i < kMidfieldersCounted; ++i) sum += highest[i];
  return sum;
}

void StepUpBehindTheMidfield(Lines& lines, float midfielders_back, const Tuning& tuning) {
  const float gap = std::abs(lines.midfielders.rear - lines.defenders.rear);
  const float up = Fall(midfielders_back, {tuning.few_are_back, kEnoughAreBack}) * (gap / tuning.step_up_divisor);
  lines.defenders.front += up;
  lines.defenders.rear += up;
}

}  // namespace pes::team_lines
