// Every number of the goalkeeper at a penalty, as PES has them.
#pragma once

#include <cstdint>

namespace pes::keeper_penalty {

struct Numbers {
  int ways = 3;                    // what he draws from: 0 one way, 1 the other, 2 he stays
  float way_deg = 180.f;           // degrees a way: way 0 lies at 0, way 1 at 180
  float step = 1.f;                // m from where he stands to the spot he is sent to
  uint32_t strike_14ths_of_48 = 14;  // he draws when the kicker's motion is 14/48 s past its mark
  uint32_t goes_after_frames = 2;  // frames after the kick before he goes the way drawn
  uint32_t reads_after_frames = 2;  // and more than so many before one who stayed reads the ball
  uint32_t looks_ahead = 250;      // frames of the ball's flight he looks through for the goal line
  float near_post = 1.2f;          // m inside the goal's side (field +8) from which he meets the ball early
  float meets_early = 0.8f;        // m before the goal line, then
  float straight_at_him = 1.2f;    // m across: a ball nearer than this comes at him
  float waits_for_a_wide_one = 0.2f;  // s after the kick before he moves for a wider one
  float waits_to_dive = 0.25f;     // s after the kick before the dive (0x140588B60) is asked
  int striking = 54;               // the kicker's action: the kick
  int no_second_try = 76;          // of the button byte: while it shows this the moment of the strike is not asked again
};

}  // namespace pes::keeper_penalty
