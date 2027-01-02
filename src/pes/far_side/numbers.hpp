// The numbers of "is he the man on the far side", to read and to tune. PES's own. Lengths are metres.
#pragma once
#include <cstdint>

namespace pes::far_side {

struct Numbers {
  int question = 5;                // of 0x140A64030 (OPEN)
  float short_of_the_box = 5;      // he is no further forward than this short of the box line
  int action = 30;                 // OPEN which of the team's actions
  float turns_apart_bonus = -3;    // off the width when he and his place turn to opposite sides of the team's heading
  float from_the_middle = 6;       // at least this far out from the middle
  float from_the_ball = 20;        // and this far across from the ball
  float ball_behind = -12;         // of 0x140A4C9A0
  float ahead_of_ball = 2;         // of 0x140A4C720
};

inline constexpr Numbers kPes{};

}  // namespace pes::far_side
