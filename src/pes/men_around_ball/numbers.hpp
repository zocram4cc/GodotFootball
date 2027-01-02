// Which team-mates of the carrier count as being up with the ball (0x140A4F230). Metres, up the pitch the attacking team's way.
#pragma once

namespace pes::men_around_ball {

struct Numbers {
  float defender_behind = 1.5f;  // the first listed defender not farther on than this behind the ball gives the line
  float line_behind = 7;         // the line is at least this near the ball
  float at_ball = 5;             // a man farther on than this behind the ball counts anyway
  float at_most_behind = 12;     // no man farther behind the ball counts
  float across = 52;             // nor one farther across from it
};
inline constexpr Numbers kPes{};

}  // namespace pes::men_around_ball
