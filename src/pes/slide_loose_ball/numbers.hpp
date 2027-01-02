// Every number of 0x140973000: may he slide for a loose ball that an opponent also goes for.
#pragma once

namespace pes::slide_loose_ball {

struct Numbers {
  float least_from_goal_m = 18.f;   // of what 0x140A714A0 measures for his team's way (INF: a goal)
  float mate_has_it = 1.5f;         // 0x140A4DD60 of the man 0x140A4EE40 names: not above this, the ball is that man's
  float ball_low_m = 0.6f;
  int early = 2;                    // urgency below this: extra care in the half he must not slide in
  float opponent_least = 1.f;
  float kmh_per_mps = 3.6f, fast_ball_kmh = 35.f;
  float urgency_full = 3.f, slow_share = 0.5f, slow_base = 1.5f;
  float opponent_facing_deg = 60.f;
  int down_action = 87;
  int foot_question = 4;            // what 0x140A58320 says of his player: which of two places of his record is read
  float level_share = 0.5f, level_base = 1.f;
  int sure = 3;                     // urgency from which the angle is not asked
  float from_side_deg = 120.f;
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::slide_loose_ball
