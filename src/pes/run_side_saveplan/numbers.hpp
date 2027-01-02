// Which side of the carrier a man runs: PES 2021 changes it when that side is taken (0x140695550). Metres, degrees.
#pragma once

namespace pes::run_side {

struct Numbers {
  float across_apart = 1;      // he is at least so much wider than the carrier
  float inside_end = 5;        // his place across at most field[0] minus this
  float apart_squared = 25;    // and at least so far from the carrier (0x1404C8EA0)
  float carrier_off = 28;      // the carrier goes the team's way within this
  float run_angle = 40;        // degrees off the team's way towards his side
  float room_half = 90, room_far = 30;  // anybody there: he takes the other side
};
inline constexpr Numbers kPes{};

}  // namespace pes::run_side
