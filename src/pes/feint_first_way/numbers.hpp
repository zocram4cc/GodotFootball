// The numbers of 0x14212C2C0 (metres, degrees and seconds unless said).
#pragma once

namespace pes::feint_first_way {

struct Numbers {
  int skill = 3;                        // OPEN which skill
  float low_ball = 0.5f;                // the ball's height
  float rising_share = 5.f;             // a low ball has to rise at least this many times its speed over the ground
  float body_off = 45.f, ball_off = 30.f, back_to_it = 150.f;  // degrees
  float room_a = 3.f, room_b = 90.f, room_c = 4.f;  // 14063DE20's (OPEN)
  float opponent_within = 5.f;
  int opponent_answer_below = 2;
  float turn_by = 180.f;
  int act = 3, kind_on_the_ball = 4, kind_turn = 0;  // the answer's act and +8 (INF)
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::feint_first_way
