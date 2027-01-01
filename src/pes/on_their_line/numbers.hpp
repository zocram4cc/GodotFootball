// The numbers PES 2021 decides with which place on their offside line a man runs to (0x14060D4D0). Metres, degrees.
#pragma once

namespace pes::on_their_line {

struct Numbers {
  int lanes_towards_ball = 5, last_lane = 32;  // lanes across, from his own towards the ball's side
  float behind_him = 180;   // added to 0x140A71260's angle for him (OPEN)
  int told = 10;            // "keep your lane" (INF)
  float lane = 6;           // m across from his place in the shape
  float straight = 15;      // degrees: within this the better ranked place wins, else the straighter one
};
inline constexpr Numbers kPes{};

}  // namespace pes::on_their_line
