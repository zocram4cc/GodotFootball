// The numbers of 0x140677700, in PES's own values. A "frame" is a logic frame ahead of now.
#pragma once
#include <cstdint>

namespace pes::ball_meet {

struct Numbers {
  int most_start = 242, search_to = 250, last_frame = 249;
  float rolling_decay = 0.9975f;                          // of the ball's speed a frame, when the path is taken to be straight
  float reach_over_m = 0.05f;                             // added to what 0x140A4EB80 gives as the reach height
  float head_per_rating = 0.01f, head_least_m = 1.0f;     // the highest ball looked at: 1 m and a centimetre a point of a rating
  float reach_round_m = 1.5f, reach_more_m = 3.0f;        // added to frames times speed
  float pitch_beyond_m = 10.0f;                           // past the end of the second limit the ball is gone
  float at_the_spot_m2 = 1.0f;
  float falling = 11000.0f;                               // over 3600 and the frame rate: how fast down
  float turn_round_deg = 140.0f;
  float near_goal_m2 = 225.0f;                            // from a goal's middle; there the kind is at least
  int near_goal_kind = 6, high_kind = 7;
  float sooner_s = 0.1f;                                  // how much sooner than the quickest opponent counts
  uint64_t actions = 4618441417868509216ULL;              // the actions (bit a number to 62) that must not be at the remembered spot
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::ball_meet
