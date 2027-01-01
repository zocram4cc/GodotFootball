// Every number of the gate each kind of thought passes before it is thought.
#pragma once

namespace pes::kind_gate {

struct Numbers {
  int dribble_team_kind = 17, back_pass_team_kind = 3, safety_team_kind = 6;  // kinds a team must be able to do
  int dribble_ability = 0x1E, back_pass_ability = 0x1C, safety_ability = 0x1D;
  int open_play = 1, other_phase = 2;   // PES's phase of the match (clock + 0x116C)
  int other_phase_action = 40;
  int free_kind_a = 13, free_kind_b = 22;  // two kinds no window holds back
  float asked_s = 0.2f, asked_kick_s = 0.4f;  // just after a ball meant for him
  float window_s = 0.5f, window_owned_s = 1.f;  // how long after BallPlayer + 0xB4 counts
  float ball_squared_m = 25.f;          // the ball within 5 m
  float turning_deg = 60.f;             // a pass kind while turning this far from his motion
  float touch_soon_s = 0.15f;
  float near_squared_m = 9.f, behind_deg = 120.f, slow_kmh = 10.f, runs_at_me_deg = 60.f;  // the opponent
  float run_speed_mps = 0.6944444179534912f;
  float height_divisor = 200.f;         // the player's byte at +0x12A7
  int no_such_event = 55;
  float far_out_squared = 225.f;        // kind 0 of a certain match mode
  int match_mode = 4;
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::kind_gate
