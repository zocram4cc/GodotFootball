// The numbers of the shot's aim point. PES's own values. Lengths are metres, angles degrees, times seconds.
#pragma once

namespace pes::shot_aim {

struct Numbers {
  float wide_of_the_goal_by = 3;   // from this near the goal line, outside the goal's width: aim past the middle of the line
  int level_none = 0, level_full = 6;  // 0x140A60340: at none the points are drawn in fully, from full not at all (OPEN what the level is)
  float drawn_in = 3;              // the goal's half width over this: how far the points are moved
  float post_share = 0.75f;        // the two points across, of the half width less the ball
  float ball = 0.217371866f;       // metres off the post
  float lane_seconds = 0.4f, lane_angle = 60, lane_width = 1;  // 0x14063DE20, the first lane
  float keeper_seconds = 0.2f;     // where the keeper will be
  float keeper_near = 4;           // nearer the man than this he is left out
  float second_width = 10, second_angle = 3, second_bonus = 0.3f;
  float second_reach_share_num = 2, second_reach_share_den = 3;  // of the distance to the point
  float turn_full = 60, turn_none = 135, turn_span = 75;  // off the way he faces
};

}  // namespace pes::shot_aim
