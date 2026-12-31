// Every number of the thought of carrying the ball on. The values are PES 2021's; this is the one place to change them.
#pragma once

namespace pes::carrier_dribble {

// What he does with the ball (the answer's move). 4 to 6 are ways of carrying it on in a direction; what each looks like is OPEN.
enum Move : int {
  kCarry4 = 4,
  kCarry5 = 5,
  kCarry6 = 6,
  kTrickLate = 8,        // INF: the moves of a man with the Scissors Feint or the Trickster style, by the moment he is at
  kTrickEarly = 9,
  kTrick = 11,           // INF: the move anybody makes
  kTrickBeforeACross = 12,
};

struct Numbers {
  float opponents_ahead_s = 0.3f;    // the opponents are placed where they will be so far ahead, or at his clip's touch
  float keeps_an_answer_s = 0.2f;    // no new thought of it this long after the last
  float around_the_touch_s = 0.1f;   // nor this long before or after his clip's touch

  float weight_at_rest = 0.1f;       // what 0x14212EC20 is told to weigh his way with (OPEN what it weighs)
  float weight_to_the_ball = 0.3f, weight_on_the_ball = 0.5f, weight_in_the_attack = 1;

  float looks_for_room_beyond_deg = 60;  // only a way that turns him so far is checked for opponents
  float room_least_m = 3;                // an opponent within 3 to 6 m of him counts, less the farther up he is
  float room_more_m = 3;
  float turns_back_deg = 135;            // beyond this an opponent on either side counts
  float past_the_opponent_deg = 30;      // and only if he is at most this much outside the turn
  float turns_away_deg = 100;            // how far he turns away, and how far he must turn to look to the spot
  float off_his_line_deg = 30;           // the point he heads for this far off his facing: no turn to the spot
  float spot_is_off_deg = 45;
  float room_to_turn = 5;                // what 0x140A4DDC0 answers must be above this

  float shows_a_trick_within_deg = 45;   // he faces within this of where he is going
  float early_before = 0.7f;             // OPEN: what the moment measures

  float takes_on_within_deg = 60;
  int blockers_at_most = 2;
  float lane_least_m = 5, lane_most_m = 15, lane_angle_deg = 60, lane_width_m = 1;

  float near_the_box_m = 3;              // a cross: from so far before the box line on
  float fast_kmh = 20;

  int trick_pause = 4;                   // thoughts of it without a trick after one
  int unknown_pause = 5;                 // after the ball event 6 (OPEN)
};

inline constexpr Numbers kPes;

}  // namespace pes::carrier_dribble
