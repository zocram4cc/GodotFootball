// The numbers of 0x14211FE20 (metres, degrees and seconds unless said; "squared" are m2).
#pragma once

#include <cstdint>

namespace pes::shot_kind {

struct Numbers {
  int no_shot = 0, plain = 1, kind_4 = 4, kind_5 = 5;  // what it answers (INF kinds of shot)
  float keeper_none = 999.f;                     // the keeper's squared distance from the target when there is none
  float turn = 360.f, half_turn = 180.f;
  int front_count_most = 1;                      // 14069A3E0's +0x10: above it the opponents in front are not looked at
  float front_far = 6.25f, front_angle = 100.f;  // an opponent within this (its +0x4C) and this angle of the shot is in the way
  uint32_t front_a = 2, front_b = 3;             // its +0x30 and +0x34 from here on count as in the way (OPEN)
  int attribute_38 = 38, attribute_38_below = 3;
  float off_foot_turn = 20.f;                    // the body's angle moved by this, to the side 14124DAD0's +0x34 names
  float near_end_margin = 5.f, angle_open = 90.f, angle_open_less = 20.f;
  float keeper_far_squared = 144.f;
  int skill_11 = 11, skill_8 = 8, skill_33 = 33, skill_34 = 34, playstyle_5 = 5;
  float far_post_off = 70.f;
  float slow_ball = 30.f, pass_off_low = 30.f, pass_off_high = 85.f;
  float close_m = 11.f;                          // of view +0xB3C (INF the distance to goal)
  int event_7 = 7;
  float opponent_cone = 220.f, opponent_reach = 10.f;
  float block_a = 8.f, block_b = 60.f, block_c = 2.f;
  uint32_t debug_colour = 0xFF0000FF;
  float keeper_near_squared = 49.f;
  float look_half = 180.f, look_far = 5.f;
  float ball_by_him_squared = 0.36000001430511475f, ball_by_him_squared_b = 0.809999942779541f;
  float angle_narrow = 60.f;
  float keeper_off_line_squared = 625.f;
  float body_share_least = 0.699999988079071f, close_8_m = 8.f;
  int power_below = 65, power_below_4 = 10;      // main +0x360's object, byte +4 (OPEN)
  float angle_small = 15.f;
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::shot_kind
