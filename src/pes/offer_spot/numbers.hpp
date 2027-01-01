// Every number of the search for a place to offer himself, metres and degrees. All are PES's own.
#pragma once

namespace pes::offer_spot {

struct Numbers {
  float aside_of_the_ball = 6.5f;  // the way is taken past a point this far across the pitch from the ball, on the side away from him
  float beyond = 10.0f;            // and this far on
  float turn_step = 2.0f;          // the ways looked along: this, twice this, ... off that way
  int ways = 9;
  float most_off_team_heading = 75.0f;
  float nearest = 4.0f, farthest = 15.0f;  // from him, along a way
  float ball_too_close_squared = 42.25f;   // 6.5 m
  float opponent_too_close = 2.5f;         // from the place
  float pass_cone = 30.0f;                 // from the ball to the place
  float own_way_wide = 24.0f, own_way_beyond = 4.0f;  // for 0x140A4FBC0, of his own way
  float farthest_wanted_squared = 10000.0f;           // 100 m from the wanted point
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::offer_spot
