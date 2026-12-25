// The style a man runs in, as PES 2021 chooses it: which group of running motions his run is mixed from.
#pragma once

#include "../runner_memory.hpp"

namespace pes::footwork {

// Pace as in ../running/numbers.hpp, lengths in metres, angles in degrees.
struct StyleNumbers {
  int tired_below = 20;                       // energy left, percent
  float wants_more = 0.15f;                   // a pace so much higher than the one he has: he speeds up,
  float surely_below = 0.825f, below = 0.895f;  // up to these shares of his highest pace; the ball at his feet counts only between them
  // The ball at his feet, where it will be in a moment.
  float frames_ahead = 20;                    // at 60 a second
  float ball_within = 3, ball_ahead = 45;
  float ball_lower_than = 0.5f;               // of his height
  float ball_runs_away_kmh = 16;              // faster than this along his way, it is not at his feet
};
inline constexpr StyleNumbers kStyle;

struct Ball {
  float distance, height;  // in a moment
  float angle;             // off the way he faces
  float speed_kmh, way_off_his;
};
bool IsAtHisFeet(const Ball& ball, float his_height, const StyleNumbers& = kStyle);

struct Run {
  bool out_of_play;       // the ball is out of play, or he runs up to a dead ball, and the scene is not about him
  bool runs_up;           // to a dead ball, INF
  int energy;             // percent
  bool may_speed_up;      // his order is one for which it matters, and he does not turn
  bool sprints;           // the order says so
  float pace, wanted_pace, highest_pace;
};
// What can be said without the ball. kDribbles is left to the caller: `ball_decides` says whether the ball has the last word.
struct Choice {
  runner::Style style;
  bool ball_decides;
};
Choice StyleWithoutTheBall(const Run& run, const StyleNumbers& = kStyle);

}  // namespace pes::footwork
