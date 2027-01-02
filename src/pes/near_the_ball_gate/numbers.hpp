// Every number of the gate. The values are PES 2021's. Metres and seconds.
#pragma once

namespace pes::near_the_ball_gate {

struct Numbers {
  float value_most = 30, value_most_checked = 15;  // of the number the caller hands in (OPEN what), and with check 0 of 0x140A64030
  float event_age_s = 4;                           // of 0x140A3E840 (INF: since the ball's last event)
  float behind_the_ball = -3.5f;                   // he is farther up than the ball by more than this
  float near_squared = 121, near_squared_checked = 256;  // 11 m, 16 m
};

inline constexpr Numbers kPes{};

}  // namespace pes::near_the_ball_gate
