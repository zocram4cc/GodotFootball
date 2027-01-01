// 0x140638FB0. Degrees.
#pragma once
#include <cmath>
#include <cstdint>

namespace pes::heading_now {

inline constexpr float kSmallTurn_deg = 10;       // a turn this small does not count
inline constexpr float kTurnStartsAt = 0.25f;     // of the way to the contact frame: before it he still faces as he did

// `to` is where the motion turns him, `flag` PES's +0x40 of what his body does.
inline float Heading(float facing, float to, uint8_t flag, uint16_t frame, uint16_t contact_frame) {
  float turn = to - facing;
  if (!(std::fabs(turn) <= 180.0f)) turn -= (0.0f <= turn ? 1.0f : -1.0f) * 360.0f;
  if (flag == 1 || std::fabs(turn) <= kSmallTurn_deg || contact_frame == 0) return facing;
  return float(frame) <= float(contact_frame) * kTurnStartsAt ? facing : to;
}

}  // namespace pes::heading_now
