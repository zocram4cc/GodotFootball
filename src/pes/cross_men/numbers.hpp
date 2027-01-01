// The numbers of PES's tests of the men around a cross.
#pragma once
#include <cstdint>

namespace pes::cross_men {

struct Numbers {
  // GoodInTheAir (0x140644210); values 49 and 29 of 0x140A61E00, skill 6 of 0x140A64230
  uint8_t tall_enough = 195, tall = 190;  // 49 is his height, by these
  uint8_t ability_good = 75, ability_very_good = 80;
  float yardstick_height = 185.0f, yardstick_ability = 80.0f;
  float skill_bonus = 0.05f;

  // IsOneGoingIn (0x140642810)
  float level_with_the_ball_m = 12.0f;
  float short_of_box_level_m = 12.5f, asked_aside_short_of_box_m = 4.0f, aside_margin_m = -8.5f;
  float abreast_m = 7.5f, short_of_box_ahead_m = 2.5f;
  float near_their_line_m = 15.0f, past_box_slack_m = 10.0f;

  // NobodyElseToStayOut (0x140644320)
  int first_role_left_out = 5;
  uint8_t least_place = 3;

  // CrossIsForHim (0x1405A7BE0) and MayBeAimedAtHim (0x1405A7FE0)
  float nearest_m2 = 64.0f, farthest_m2 = 2025.0f;
  float cone_deg = 45.0f, cone_wide_deg = 60.0f, stick_cone_deg = 50.0f;
  float at_his_feet_m2 = 4.0f, at_his_feet_margin = 2.0f;

  // FreeManForTheCross (0x140617A10)
  float near_goal_m2 = 625.0f;
  float reach_m = 80.0f, room_m = 25.0f;

  // CrossTarget (0x140596C30)
  float run_on_m = 7.0f, line_half_width_m = 100.0f;
};

inline constexpr Numbers kStock{};

}  // namespace pes::cross_men
