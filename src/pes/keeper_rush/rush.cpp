#include "rush.hpp"

#include <cstdint>

namespace pes::keeper_rush {

float Share(float value, float low, float high) { return value > low ? value < high ? (value - low) / (high - low) : 1 : 0; }

float Between(float share, float at_none, float at_all) {
  constexpr float kPercent = 100;
  return (at_all - at_none) * share * kPercent / kPercent + at_none;
}

Reading ReadsAPass(float awareness, float fps, const Numbers& numbers) {
  const auto& n = numbers.at_the_man;
  const float reads = Share(awareness, n.reads_from, n.reads_fully);
  return {.last_frames = uint16_t(int(Between(reads, 0, fps * n.reads_in_last_seconds))),
          .after_frames = uint16_t(int(Between(reads, fps * n.reads_after_seconds, fps * n.reads_after_seconds_best)))};
}

bool ComesFromTheSide(float goal, Style style, const Numbers& numbers) {
  constexpr float kHalf = 180, kFull = 360;
  const float side = style == Style::kOffensive ? numbers.at_the_man.side_angle_offensive : numbers.at_the_man.side_angle;
  return (0 < goal && goal < side) || (kHalf - side < goal && goal < kHalf) || (kHalf < goal && goal < side + kHalf) || (kFull - side < goal && goal < kFull);
}

float WideAfter(float his_own_time, float opponent_later_than, float fps, Style style, const Numbers& numbers) {
  const auto& n = numbers.at_the_man;
  const float after = Between(Share(his_own_time, fps * n.wide_from_seconds, fps * n.wide_to_seconds), opponent_later_than + opponent_later_than, opponent_later_than);
  return style == Style::kOffensive ? after * n.wide_offensive : after;
}

float Sooner(Style style, const Numbers& numbers) {
  const auto& n = numbers.at_the_ball;
  return style == Style::kDefensive ? n.sooner_defensive : style == Style::kOffensive ? n.sooner_offensive : n.sooner;
}

WithAMate SharesWithAMate(Style style, bool ball_in_the_box, bool far_out, float fps, const Numbers& numbers) {
  const auto& n = numbers.at_the_ball;
  WithAMate with = {.ahead = fps * n.mate_ahead_seconds, .later = fps * n.mate_later_seconds};
  if (style == Style::kOffensive) {
    with.later = fps * n.mate_later_seconds_offensive;
    if (ball_in_the_box && far_out) with.ahead *= n.mate_ahead_far_out_offensive;
    return with;
  }
  if (style == Style::kDefensive) with.later = fps * n.mate_later_seconds_defensive;
  if (!far_out) with.later *= n.mate_in_the_box;
  else if (ball_in_the_box) with.ahead *= n.mate_ahead_far_out;
  return with;
}

float LeavesItFrom(float box_line, Style style, const Numbers& numbers) {
  const auto& n = numbers.at_the_ball;
  return style == Style::kDefensive ? box_line + n.leaves_out_to_defensive : style == Style::kOffensive ? box_line + n.leaves_out_to_offensive : box_line;
}

}  // namespace pes::keeper_rush
