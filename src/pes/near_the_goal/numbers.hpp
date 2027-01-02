// The numbers of whether a man is near the goal while the ball is not yet far up. Values are PES's own, as the program holds them.
#pragma once

namespace pes::near_the_goal {

struct Numbers {
  float strict_m = 1;  // the limit for the ball taken so much shorter
  float within_m = 25;
};

}  // namespace pes::near_the_goal
