// Whether a man of role 2 is on the ball's side with the ball out wide (0x140529E50).
#pragma once

#include <cstdint>

namespace pes::ball_side_wide {

inline constexpr int32_t kTheRole = 2, kTakenState = 2;

inline float Sign(float v) { return 0.0f > v ? -1.0f : 1.0f; }

}  // namespace pes::ball_side_wide
