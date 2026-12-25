// Every number behind how well a man strikes the ball. The values are PES 2021's; this is the one place to change them. Points are those of the
// abilities, 40 to 99.
#pragma once
#include "../bands.hpp"

namespace pes::kick_skill {

struct Numbers {
  float skill_bonus = 5;                      // points, for each player skill made for this kick

  // He took his time over the kick, and stood towards the target when he began.
  struct Settled {
    Band seconds = {0.15f, 0.3f};             // from the start of his swing: no bonus, the whole one
    Band turned = {60, 120};                  // degrees from where he stood to the target: the whole bonus, the least one
    float least_bonus = 2, facing_bonus = 8;  // points; the second comes on top when he faces the target
  } settled;

  // His weaker foot: Weak Foot Usage 0 to 3 takes away less and less.
  struct WeakFoot {
    Band usage = {0, 3};
    float always_lost = 3;                    // points, even at the best usage
    float lost = 12, lost_with_the_instep = 22;
  } weak_foot;

  // From points to skill, 0 to 1 and a little over: steep in the middle, almost flat for the best.
  struct Curve {
    struct Piece {
      float from_points, from_skill, gain, over_points;
    };
    Piece poor = {40, 0, 0.1f, 20};           // under 40 points he has none
    Piece good = {60, 0.1f, 0.85f, 35};
    Piece best = {95, 0.95f, 0.05f, 4};
  } curve;
};

inline constexpr Numbers kPes;

}  // namespace pes::kick_skill
