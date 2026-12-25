// Every number behind how much the opponents hamper a kick. The values are PES 2021's; this is the one place to change them.
#pragma once

namespace pes::kick_pressure {

struct Numbers {
  int opponents = 3;               // the nearest ones count

  // PES weighs four things and their products; the weights look fitted, not chosen.
  // Metres between the two; degrees between the way to the opponent and the way to the target; degrees between where the two face; what he is doing.
  struct Weights {
    float side_and_distance = 0.012021291069686413f, facing_and_distance = 0.0001723970053717494f, doing_and_distance = 0.09834727644920349f;
    float facing_and_side = 0.00019764300668612123f, doing_and_side = 0.0013995419722050428f, doing_and_facing = 0.002476111985743046f;
    float distance = -2.2503371238708496f, side = -0.048660777509212494f, facing = -0.0029828210826963186f, doing = 2.7572925090789795f;
    float always = 8.718459129333496f;
    float of_all = 0.1f;
  } weights;

  // What the opponent is doing, less the kicker's skill squared times the second.
  struct Doing {
    float threat, less_for_skill;
  };
  Doing keeper = {2, 1.5f}, keeper_against_chip = {1, 0.7f};
  Doing kicking = {0.8f, 0.6f}, kicking_both_early = {1.3f, 0.4f};
  Doing action_11 = {1.3f, 0.8f}, actions_13_and_14 = {1, 0.7f}, action_21 = {-1, 0}, other = {0, 0};
};

inline constexpr Numbers kPes;

}  // namespace pes::kick_pressure
