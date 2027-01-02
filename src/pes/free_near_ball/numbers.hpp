#pragma once

namespace pes::free_near_ball {

struct Numbers {
  int first_run = 29, last_run = 31;  // the kinds of run this reason stops: which, OPEN
  float before_line = -7.f;           // argument of 0x140A4C9A0: metres against a line, which: OPEN
  float wide = 15.f;                  // metres from the middle of the pitch: wider than this he is on a wing
  float wing_reach_squared = 484.f;   // m2: 22 m of the team's place
  float central_across = 25.f, central_along = 12.f;  // metres off the team's place
  float opponent_room = 3.2f;         // metres, argument of 0x140A4E250
  float past_line = 2.f;              // metres past the field's line at +0x18 still allowed
};

}  // namespace pes::free_near_ball
