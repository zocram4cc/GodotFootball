// The numbers of 0x142120E60, as PES has them.
#pragma once

namespace pes::kick_allowed {

struct Numbers {
  int foot_listed = 38, foot_listed_enough = 3;  // 0x14063D8A0(38) under 3: the other foot's side counts against
  float foot_turn_deg = 20.0f, turn_allowed_deg = 200.0f, turn_allowed_weak_deg = 60.0f;
  float facing_within_deg = 90.0f;
  float pressing_within_m2 = 6.25f, pressing_ahead_deg = 100.0f;
  float pressure_room = 5.0f, pressure_takes_deg = 20.0f;  // +0xB3C against +0xB54 of the view
  float far_m = 15.0f, keeper_far_m2 = 25.0f;
  float third = 3.0f;
  float ball_away_over_m2 = 0.64000004529953f, ball_away_m2 = 0.809999942779541f;  // 0.8 m and 0.9 m
  float keeper_beyond_m2 = 100.0f, keeper_out_m2 = 400.0f;
  float facing_low_deg = 60.0f, facing_from_deg = 30.0f, facing_span_deg = 60.0f, facing_weight = 0.20000000298023224f;
  float skill_adds = 15.0f, ability_from = 80.0f, ability_to = 105.0f, ability_span = 25.0f;
  int skill_a = 33, skill_b = 34;  // OPEN: which two skills
};
inline constexpr Numbers kPes{};

// 0 up to `from`, 1 from `to` on. A value or an end that is not a number goes on to the slope, as PES's jumps do.
inline float Ramp(float value, float from, float to, float span) {
  if (from >= value) return 0.0f;
  if (value >= to) return 1.0f;
  return (value - from) / span;
}

}  // namespace pes::kick_allowed
