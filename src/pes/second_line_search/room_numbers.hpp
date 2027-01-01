// The numbers of 0x1405A3080: whether a spot is a man's to run to, against the runs and places of his mates.
#pragma once

namespace pes::second_line_search {

struct RoomNumbers {
  // How near a mate's target may lie to the spot: (6 + 3 * depth)^2 squared metres. depth 0..1 grows toward the pitch's middle line and its sides.
  float reach_m = 6.0f;
  float reach_depth_m = 3.0f;
  float wide_margin_m = 2.0f;        // added to pitch +0x14 and +0x1C for the ramp across
  float my_bonus_m = 5.0f;           // metres in my favour held back while the run is not mine yet
  float forward_deg = 40.0f;         // my way is forward when it is off the side's heading by less than this
  float across_behind_slack_m = -4.0f;
  float across_from_deg = 65.0f;     // from here to 90 degrees off the heading the crossing penalty grows ...
  float across_to_deg = 90.0f;
  float across_full_m = 5.5f;        // ... up to this
  float flag_bonus_m = 5.0f;         // 0x140A6E320 of a man's byte 1 says yes
  float turned_around_deg = 360.0f;
  float way_slack_m = 10.0f;         // handed to 0x1405976D0
  float same_lane_m = 5.0f;          // of my own flagged target and the spot
  float crowding_order1_m2 = 64.0f;  // a mate with order 1 and his flag whose 0x140A76240 lies this near the spot is passed over
  float order_age_s = 0.2f;          // a mate's order must be this old
  float line_slack_m = 5.0f;         // of the mate against 0x140599D90
  float mate_across_m = 8.0f;        // and this near across from me
  float busy_reach_m2 = 144.0f;      // reach^2 for a mate with a task when I have none and 0x140A4D2C0 agrees
  float other_half_reach_m2 = 25.0f; // at most, when his target and the spot lie on two sides of the ball
  float runner_near_m2 = 144.0f;     // 0x1404C8EA0 under this: the two ways are compared
  float same_turn_deg = 10.0f;
  float parting_from_deg = 24.0f;    // from here to 70 degrees between our ways the reach grows: (6 + 5 * share)^2
  float parting_to_deg = 70.0f;
  float parting_span_deg = 46.0f;
  float parting_reach_m = 5.0f;
  float free_mate_penalty_m = 7.0f;  // a mate whose run is not his own yet
  float behind_slack_m = -3.0f;      // a mate behind me gets this many more metres
  float behind_m = 3.0f;
  float forward_mate_deg = 45.0f;
  float forward_mate_slack_m = 3.0f;
  float forward_mate_m = -3.0f;
  float wider_mate_m = -7.0f;        // he goes outside pitch +0x1C and stands wider than me
  float not_behind_slack_m = -5.0f;
  float striker_penalty_m = 7.0f;
  float short_way_m = 2.5f;          // under this, a mate whose way is 5 m longer than mine is not asked further
  float short_way_margin_m = 5.0f;
};

}  // namespace pes::second_line_search
