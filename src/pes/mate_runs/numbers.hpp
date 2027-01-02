// The numbers of "is a mate already on his way", to read and to tune. PES's own. Lengths are metres, angles degrees, times seconds.
// INF: what the number is for is read from how it is used, not known.
#pragma once

namespace pes::mate_runs {

struct Numbers {
  float asks_anyway_from = 70;        // with less than this only a man whose own action is `my_action` asks
  int my_action = 47, run_action = 30;  // OPEN which of the team's actions
  int kind_that_ends_it = 25;         // OPEN: a mate's answer of 0x140A580A0 under which nobody looks further
  float carrier_faces = 90;           // degrees off the place under which the carrier can play there
  float carrier_motion_turn = 100;    // or, in some motions, this far off his motion's own direction
  float run_seconds = 0.2f;           // a run must last this
  float since_seconds = 0.5f;         // and since his time at 0x14A8 this
  float far = 55, near = 20;          // of 0x14044E020's measure: beyond far no mate counts, within near every one
  float ball_before = -10, his_before = -3.5f, my_before = -3;  // m, of the two questions about the ball's line
  float wide = 12;                    // m from the middle of the pitch
  float ball_near_squared = 144;      // m^2
  float ahead_of_ball = -7;           // m
  float long_run_seconds = 1;
  float lane_angle = 40, lane_length = 10;  // of 0x140A4E720 (INF)
};

inline constexpr Numbers kPes{};

}  // namespace pes::mate_runs
