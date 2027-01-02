// What 0x140582E10 holds fixed: looking along the ball's course for where a man can meet it.
#pragma once

namespace pes::meet_ball {

struct Numbers {
  float opponents_later_seconds = 0.6f;  // done at once if the other side's first man needs this much longer than asked
  float slow_ball_kmh = 40.0f, off_course_deg = 90.0f;
  float soon_seconds = 1.4f;             // the other side there sooner than this: take the first chance
  float turn_deg_marked = 40.0f, turn_deg = 18.0f, least_off_deg = 20.0f, most_off_marked_deg = 104.0f, most_off_deg = 110.0f,
        wide_off_deg = 60.0f;
  float behind_him_deg = 60.0f;          // the ball's place this far off where he faces
  float volley_height_m = 2.0f;          // a ball lower than this where the first chance is ends the search
  float zone_front_deg = 45.0f, zone_side_deg = 110.0f, zone_back_deg = 135.0f;
};

inline constexpr Numbers kPes{};

}  // namespace pes::meet_ball
