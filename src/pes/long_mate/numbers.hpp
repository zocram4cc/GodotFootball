// The numbers of the long ball's receiver and of breaking a kick off. Values are PES's own, as the program holds them.
#pragma once

namespace pes::long_mate {

struct Numbers {
  float aims_ahead_s = 1;          // seconds: a long ball is judged at where the man will be then
  float own_flank = 0.5f;          // of the half length (26.3 m): the carrier farther from the middle line than this ...
                                   // ... may not hit a target wider than the goal area on the other side
  float shortest_m = 20;           // metres from the ball to the target
  float across_most = 1.25f;       // of the half width: metres between ball and target across the pitch, at most
  float facing_off_deg = 90;       // degrees between where he faces and the target
  float central = 2.0f / 3;        // of the half width: a target nearer the middle than this is central
  float mate_ahead_m = 15;         // metres the man has to be farther up than the carrier
  float mate_from_goal_squared = 1600;  // of PES's ranking of the men by the goal: 40 m, squared
  float lone_squared = 400;        // a mate of his within 20 m of him, squared
  float crowd_within_m = 3;        // opponents this near him ...
  int crowd_most = 1;              // ... at most so many
  float area_centre = 0.5f;        // of the half width (17 m): what counts as the middle for the team's Attacking Area
  float lane_length_m = 6;         // the lane from the ball towards the target
  float lane_angle_deg = 20;
  float lane_width_m = 1;
  float lane_ahead_s = 0.2f;

  // The other kind of long ball, which 0x1421240B0 is asked for by its third argument.
  float other_shortest_m = 15;
  float running_kmh = 10;          // the man the ball is for, faster than this ...
  float running_off_deg = 100;     // ... may not run farther than this from the way his team attacks
  float beyond_across_m = 15;      // the first opponent at or beyond the target, this near it across the pitch, is the one to beat
  float beyond_farther_m = 3;      // he may not be farther up than the target by more
  float beyond_heading_deg = 30;   // a pass this close to the way of the attack ...
  float beyond_across_ball_m = 10; // ... has to go at least this far across
  float other_across_most_m = 45;

  // Breaking a kick off.
  float kick_left_s = 0.15f;       // seconds before the foot meets the ball: later nothing is broken off
  float place_moved_squared = 9;   // 3 m, squared
  int how_poor = 1;                // openness (0 to 5) a pass of the choices 4, 6 and 10 has to be above
  float pass_difficulty = 1;
};

}  // namespace pes::long_mate
