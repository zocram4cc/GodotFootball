// When the referee ends a half: not when the time is up, but at the first quiet moment after that. Nothing here knows PES's memory.
#pragma once
#include <cstdint>

#include "../match_steps/stoppages.hpp"

namespace pes::match_periods {

struct Touch {
  int32_t kind;   // PES's number
  int player;     // 0 to 21, or somebody who is not on the pitch
  int side;
  uint32_t frames_ago;
  bool unknown_1C;
};

struct Moment {
  uint32_t frames_per_second;
  float half_length, box_line, box_half_width;  // metres from the centre
  restart::Spot ball, ball_before;              // now and a frame ago
  float ball_moves_x, ball_moves_z;             // metres a second
  int forward;                                  // the way the side attacks that has the ball or had it last: 1 or -1
  bool side_has_ball;
  uint32_t unknown_11A0;                        // INF: frames since the last restart
  Touch last, before_last;
  uint32_t frames_since_kick;                   // INF
  float first_at_ball[2];                       // frames until the first man of each side is at the ball
  restart::Spot ball_then;                      // where it will be when the first of all is there
  int holder_forward;                           // the way the holder's side attacks; 0 nobody holds it
  // What the judge has decided in this very frame.
  restart::Restart next;
  match_steps::Reason next_reason;
  float next_forward, next_spot_x;
};

// PES's layout, in the judge.
struct Waiting {
  uint32_t since_time_up, unplayed;  // frames
  int32_t away_from_goal;            // frames, negative for the side that attacks the other way
};

// Asked in every frame once the time is up; counts on in `waiting`.
bool IsMomentToEnd(const Moment& now, Waiting& waiting);

}  // namespace pes::match_periods
