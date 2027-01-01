// What the choice between two markers weighs (0x14052A820). Points: the more a man has, the better he is placed to take the opponent.
#pragma once

namespace pes::mark_whom {

struct Numbers {
  // Where the two and the opponent are judged.
  float push_other_mode_m = 30.0f;   // m: how far forward a line man's place is moved while the opponent is short of the line
  float push_m = 15.0f;              // the same in the match mode 1
  float push_asked13_m = 20.0f;      // mode 1 with team question 13
  float push_margin_m = 15.0f;       // how far past the offside line the opponent still counts as short of it

  // He already has this opponent.
  float had_him = 3.0f;            // points
  float had_him_less = 1.5f;       // in line 2, or with team question 13
  float had_him_asked = 2.0f;      // more with team question 11 or 14

  // The way to the opponent.
  float any_way = 1.0f;              // points off for not being on him already
  float busy = 5.0f;                 // points off while in an action that holds him
  float far_from_point_from_m = 20.0f, far_from_point_to_m = 40.0f;  // the opponent's distance to the analysis' point, 0 to 1

  // Being level with him.
  float level_points = 10.0f;        // for his side of the goal bearing, times how near the formation place is
  float off_lane_points = 10.0f;     // off for being aside of him
  float place_near_m = 10.0f, place_far_m = 20.0f;  // full points up to near, none from far

  // Goal side.
  float goal_side_bearing_deg = 20.0f, goal_side_angle_deg = 30.0f;
};

inline constexpr Numbers kPes{};

}  // namespace pes::mark_whom
