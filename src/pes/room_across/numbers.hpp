// The numbers of how much room a man has across (0x140597BD0), read from PES's program. Lengths in metres.
#pragma once

namespace pes::room_across {

struct Numbers {
  float pressed_angle_deg = 100.0f;  // 0x140A4E720 on him: with it true he has none
  float pressed_reach_m = 20.0f;
  float counted_m = 10.0f;           // opponents further across than this are not looked at
  float ahead_margin_m = -0.5f;      // of PES's test of him against the opponent (0x140A4C720)
  float marker_margin_m = -3.0f;     // the same for the one 0x140A62850 names (INF: his marker)
  float none_across_m = 5.5f;        // this near or nearer: no room
  float all_across_m = 9.0f;         // from here on: all of it
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::room_across
