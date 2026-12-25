// Every number of the set pieces: who takes them, and how the wall stands. The values are PES's.
#pragma once

namespace pes::set_pieces {

struct KickOffNumbers {
  float side_men_farther_m = 15;  // side midfielders and wingers count as so much farther away
  float middle_half_width_m = 18;
  float middle_men_nearer_m = 12;  // and whoever plays in the middle as so much nearer
};

struct ThrowInNumbers {
  float farthest_m = 500;
  float full_back_nearer_m = 20;       // a full back throws unless another man is so much nearer
  float middle_men_farther_m = 10;     // defensive and attacking midfielders would rather not
};

struct FreeKickNumbers {
  float short_below_m = 32;   // to the other goal: the taker of short free kicks
  float long_below_m = 60;    // the taker of long ones; from farther away nobody is set down for it
  float keepers_below_m = 28;  // to the own goal: the goalkeeper kicks, unless the ball lies far out to the side
  float own_men_within_m = 65;  // the nearest man takes it only if his place is so near
};

struct WallNumbers {
  float ball_away_m = 9.15f;
  float beside_post_m = 1.3f;  // a wall of two or more covers this much beyond the near post
  int most_men = 7;

  // Special places
  float at_the_goal_line_m = 7.5f;  // so near to the line one man is enough
  float beside_area_below_m = 28;   // to the goal, from beside the penalty area
  int men_beside_area = 2, men_at_areas_corner = 3;
  float areas_corner_m = 5;  // from the area's front line
  float before_area_m = 3, middle_half_width_m = 10;
  int men_in_the_middle = 6;

  // Elsewhere: by the distance to the goal, fewer the more the ball lies to the side
  float near_m = 25, middling_m = 29, far_m = 32, very_far_m = 36, no_wall_from_m = 40;

  // And never fewer than two in and around the penalty area
  float off_the_line_m = 2, around_area_m = 6;
  int fewest_near_area = 2;

  float by_height_below_m = 1024;  // INF: PES surely meant 32 m, squared; so it holds everywhere
  float by_height_half_width_m = 15;
};

// The men of a wall, and the extra ones when the ball lies in front of the goal: all of them up to one angle, none from the other on.
struct WallSize {
  int men, extra;
  float full_until_deg, none_from_deg;
};
inline constexpr WallSize kNearWall = {4, 2, 20, 40}, kMiddlingWall = {3, 2, 30, 45}, kFarWall = {2, 2, 30, 40}, kVeryFarWall = {1, 1, 40, 50};

}  // namespace pes::set_pieces
