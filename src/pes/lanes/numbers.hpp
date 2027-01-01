// The numbers behind the questions about a free way.
#pragma once
#include <cstdint>

namespace pes::lanes {

struct Numbers {
  // Who stands in a way (men_in_the_way.hpp).
  float turned_back_degrees = 180.0f;   // degrees: from the way's direction to straight back
  float full_circle_degrees = 360.0f;   // degrees
  float cone_share = 0.5f;              // of the way's opening: the half on one side
  float cone_margin_degrees = 10.0f;    // degrees added to that half
  float cone_least_degrees = 90.0f;     // degrees: never asked narrower than this of an opponent
  uint32_t side_size = 11;              // men of a side
  uint32_t last_man = 21;               // the highest index of a man on the pitch
  uint32_t list_size = 11;              // entries the list holds
  uint32_t nobody = 255;                // index: no man

  // Whether an opponent can cut a ball (cut_the_ball.hpp).
  float behind_the_ball_m = 0.5f;       // m: further behind the ball than this he cannot
  float same_bearing_degrees = 20.0f;   // degrees: our man and the place, seen from the ball
  float man_near_way_m = 0.7f;          // m off the way, on one side of it: our man counts as on it
  float beside_our_man_m = 1.5f;        // m: an opponent closer than this to our man's offset is shut out by him
  float run_pace = 17.7f;               // OPEN: divides `run_scale` into the metres off the way an opponent covers per second
  float run_scale = 100.0f;             // OPEN
  float body_m = 0.6f;                  // m: added to what he covers
  float surely_cuts_m = 0.5f;           // m off the way: this close he cuts however short the time

  // Where a run along a path ends up (along_path.hpp).
  float standing_km_h = 1.0f;           // km/h: a pace not above this goes nowhere

  // Which parts of the pitch a place lies in (pitch_parts.hpp).
  float channel_depth_m = 8.0f;         // m before the penalty area's front line: where the deep part of a flank begins
  float flank_from_m = 12.0f;           // m from the halfway line: where the flank short of that begins

  // Who is up with the ball (up_with_the_ball.hpp). "Behind" and "ahead" are along the given direction of play.
  float back_man_behind_m = 1.5f;       // m behind the ball: as far back as this, the first listed man marks the line
  float line_most_behind_m = 7.0f;      // m: the line is taken no further behind the ball than this
  float near_ball_behind_m = 5.0f;      // m behind the ball: nearer than this a man counts
  float ahead_of_line_m = 12.0f;        // m ahead of the line: this far ahead of it he counts too
  float never_behind_m = 12.0f;         // m behind the ball: further back a man never counts
  float most_across_m = 52.0f;          // m across from the ball

  // Putting two lists of men in order (rank_lists.hpp).
  uint32_t no_place = 10;               // the place noted for a man in neither list

  // Whether one opponent alone watches a place (only_him_near.hpp).
  uint32_t least_level = 100;           // from this level byte up the answer is no, OPEN what it counts
  float others_clear_m2 = 25.0f;        // m2: 5 m over the ground, no other opponent closer
  float furthest_m2 = 1000000.0f;       // m2: the nearest is looked for within 1 km
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::lanes
