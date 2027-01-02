// The numbers of the choice of the man who faces the other side's carrier (0x140531E00), as PES has them.
#pragma once

namespace pes::defender_search {

struct FaceNumbers {
  int gegenpress = 13, none_from_level = 3;  // the order 13 and the answer of 0x140529430 from which there is no choice
  float goal_way_within_m2 = 1600.0f;        // the ball within 40 m of the own goal: the way to guard is to the goal
  float keep_range = 160.0f, keep_reach = 13.0f;  // what 0x140A53D30 is asked for the man already chosen
  float spot_ahead_m = 3.0f;                 // the spot is 3 m from the ball towards the own side's forward
  float search_range = 70.0f, search_reach = 15.0f, search_slack = 3.0f;  // what 0x140A4FBC0 is asked
  float line_near_m = 10.0f, line_far_m = 25.0f;  // the ball 10 to 25 m beyond the side's offside line widens the search ...
  float range_more = 130.0f, reach_more = 5.0f, reach_base = 10.0f;  // ... by this range, and reach from 10 to 15
  float aside_goal_m2 = 784.0f;              // within 28 m of the other goal line's middle the way is to it
  float full_deg = 20.0f, none_deg = 65.0f, per_deg = -45.0f, worth_m = 2.5f;  // a man on the way counts up to 2.5 m nearer
  float loop_slack = 3.0f;
  float keeps_by_m = 1.5f;                   // a new man must be this much nearer than the one before
};
inline constexpr FaceNumbers kFace{};

}  // namespace pes::defender_search
