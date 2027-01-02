// The numbers of the room ahead (PES 0x140A4DDC0).
#pragma once

namespace pes::room_ahead {

struct Numbers {
  float turn = 360.f;       // degrees
  float stretch = 2.f;      // each touch line is laid twice as long as the pitch is wide or long, so a corner is not missed
  float far_m = 1000.f;     // m: the point he would reach going straight on, surely off the pitch
  float none = -1.f;        // answered when no line is found
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::room_ahead
