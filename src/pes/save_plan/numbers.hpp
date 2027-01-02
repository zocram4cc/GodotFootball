// The numbers PES 2021 decides with when the goalkeeper plans what to do before a save (0x14058F430, 0x1405863D0). Metres, seconds, km/h,
// degrees. Change one here and he decides differently: README.md says what each does.
#pragma once

namespace pes::save_plan {

struct Numbers {
  // Will anybody get in his way (0x14058F430).
  struct Disturbed {
    float beside_squared = 3.0f;  // m², an opponent farther from him than this who has kicked is still looked at
    float half_turn = 130;        // degrees either side of the way to the ball
    float look_ahead = 3.0f;      // metres
    int tolerated = 2;            // 0x140A4E720 answers a degree; below this nobody disturbs him
  } disturbed;

  // Does he come out and play the loose ball (0x1405863D0).
  struct ComesOut {
    float seconds = 2;                  // he must be at the ball within this
    float near_squared = 16;            // m², from the ball now
    float will_be_near_squared = 16;    // m², he, running on as he does, from where the ball will be then
    float faces_within = 90;            // degrees off the way up the pitch
    float our_half = -5;                // m, the ball at least so far towards our goal
    float inside_the_edge = 1.8f;       // m inside the box's lines counts as deep in the box
    float deep_soonest_a = 0.24f, deep_soonest_b = 0.1f;  // s, their man is there later than both together
    float deep_latest = 0.525f;         // s
    float deep_ball_low = 0.5f;         // m, height after deep_soonest_a
    float edge_soonest = 0.1f, edge_latest = 2.2f;  // s
    float edge_runs = 8;                // km/h, he must be moving at least so fast
    float out_their_latest = 3;         // s, outside the box
    float out_ball_seconds = 2, out_ball_part = 3;  // the ball passes him within 2 s / 3
    float free_far_squared = 25;        // m², in the goal area with nobody on it: their nearest man farther than this
    int free_their_seconds = 3;         // and later than this: no
  } comes_out;

  // Does a ball of middling speed stay with him (0x14058F220). The 100 frames of the match clock serve as the die.
  struct Holds {
    float slowest = 60, fastest = 80;  // km/h
    float at_him = 0.7f;               // metres from the ball
    float reach = 0.9f;                // of his height: a ball below it
    float facing = 30;                 // degrees: so squarely before him it is not asked
    float catching_from = 40, catching_full = 99;
    float frames_in_100 = 20, better_takes = 19;  // yes in this many frames of 100, fewer the better he catches
  } holds;

  // Along the ball's way: where can he still play it (0x14058BD90).
  struct Reach {
    float slow_ball = 25, faces_away = 90;  // km/h, degrees: below or above, the quick ways are considered
    float pass_moves = 5;                   // km/h, of the speed handed in, asked for the first two kinds
    float their_seconds = 2;                // their man there sooner: hurry
    float off_the_line = 15;                // degrees: the ball's place off the way handed in
    float faces_fully = 10, side_on_from = 60, side_on_to = 150;  // degrees
    float out_of_the_box = 0.5f;            // m beyond the box's line counts
    float turned_away = 60;                 // degrees: with an answer already, the search ends
    float ahead = 45, beside = 110, behind = 135;  // degrees off his front: which way the ball is
  } reach;
};
inline constexpr Numbers kPes{};

}  // namespace pes::save_plan
