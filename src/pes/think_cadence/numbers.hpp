// Every number behind how often a man of PES's thinks, with its meaning. The values are PES 2021's; this is the one place to change them. "Every" counts
// frames: 1 each frame, 3 each third.
#pragma once

namespace pes::think_cadence {

struct Numbers {
  // A man of the field.
  int waiting_or_pressing_every = 2;  // he waits for a pass, breaks the line, delays or presses
  int marking_every = 3;              // he marks, or makes a run near the line of the defence
  int otherwise_every = 3;
  float near_the_line = 5;            // m before the opponents' line of defence: a run there counts as near it

  // The goalkeeper.
  int far_times_a_second = 5;         // the ball away from him: so often he thinks (PES divides its ticks a second by this)
  int far_in_a_save_every = 9;        // in a save or a jump, the ball 30 m or more away
  int ball_a_while_away_every = 2;    // in his third, the ball ball_wait_s or more from him
  float his_third = 3;                // the ball is in his third if it is farther up its half than 1 / this of the half
  float ball_near = 5;                // m: every frame
  float ball_in_reach_squared = 42.25f;   // 6.5 m, squared, in a save or a jump: every frame
  float ball_close_squared = 900;     // 30 m, squared: nearer he looks at where it flies and where he runs
  int ball_wait_s = 3;                // in his third, the ball this long away from him: every second frame
  float flies_at_him = 45;            // degrees: the ball's way against the way from it to him
  float runs_at_it = 135;             // degrees: his way against the way from the ball to him

  // A man held back (0x140A54220) who goes on with his last order slows down.
  float held_back_slows_after_s = 0.1f;       // to the second of PES's paces at most
  float held_back_slows_more_after_s = 0.3f;  // to the first
};

inline constexpr Numbers kPes;

}  // namespace pes::think_cadence
