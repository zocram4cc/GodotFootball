// 0x1406B10D0. A speed of 0 or less counts as 1.
#pragma once
#include <cstdint>

namespace pes::motion_ticks {

// `frame` is bits 13..20 of the motion's entry, plus 2 in a byte. Frames are made for 60 a second.
inline uint32_t Ticks(uint8_t frame, float speed, float frames_a_second) {
  if (!(0.0f < speed)) speed = 1.0f;
  float ticks = float(frame);
  ticks += ticks;
  ticks /= speed;
  ticks *= frames_a_second / 60.0f;
  return uint32_t(ticks + 0.5f);
}

}  // namespace pes::motion_ticks
