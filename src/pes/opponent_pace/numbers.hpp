// The numbers of "is this opponent on the move with the ball, and at what pace" (0x140676F40); PES's values.
#pragma once

namespace pes::opponent_pace {

struct Numbers {
  float facing_within_deg = 65.0f;  // the expected man, off his side's forward
  float ready_near = 5.0f, waiting_near = 10.0f;  // 0x14044E0D0; OPEN: its unit
  float kmh_share = 0.6944444f;
  float pace_kmh_0 = 11.0f, pace_kmh_3 = 16.0f, pace_kmh_4 = 20.8f;  // by 0x140A75BE0
  float fast_over_kmh = 20.0f, slow_share = 0.5f, slow_adds_kmh = 5.0f;
  float noted_kmh = 12.75f, waiting_kmh = 16.0f;
  float blend_from = 0.2f, blend_to = 0.6f, blend_least_kmh = 1.25f, blend_full = 60.0f;
  float free_ball_share = 0.6f;
};

}  // namespace pes::opponent_pace
