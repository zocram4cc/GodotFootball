// The numbers of "is the high ball going that way" (0x14062FE40); PES's values.
#pragma once

namespace pes::ball_goalward {

struct Numbers {
  float height_at_least_m = 1.5f, unknown04_at_most = 2.0f, within_deg = 75.0f;
};

}  // namespace pes::ball_goalward
