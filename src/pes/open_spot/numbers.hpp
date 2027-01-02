// The numbers PES 2021 decides with where a man runs to get open for the carrier (0x14060D960). Metres, degrees, seconds.
#pragma once

namespace pes::open_spot {

struct Numbers {
  float carrier_turned = 105;        // the carrier faces so far off the team's way
  float zone_ahead_slack = 5;        // handed to 0x140A4C720 with my place (OPEN)
  float line_slack = -12;            // and with their line
  float zone_across = 20;            // the zone at most so far across from me
  int ways = 7;                      // ways tried per zone,
  float first_way = 45, way_step = 15, back = 180;  // from here on, turned round for a side that attacks downwards
  float inside_box_width = 5;        // the spot so far inside the box's side line
  float run_longest_squared = 484, run_shortest_squared = 49;
  float pass_longest_squared = 324, pass_shortest_squared = 36;
  int forward_role = 7;              // from this role on:
  float straight = 25;               // degrees: off the team's way by more, he stays on his side of the middle
  float level = 3, apart = 10, line_give = 4, pass_across = 24;
  float run_across = 14, run_across_other_side = 6.5f, ball_far_across = 15, middle = 2;
  float beside = 5.5f;               // spot level with me and with the ball
  float carrier_can = 82;            // degrees the pass may lie off the carrier
  float room_ahead = 90, room_far = 7;
  float their_clear = 6;             // 0x140A4F720 around the spot (OPEN)
  float run_off_pass = 30, pass_off_way = 55, run_off_carrier = 20;
  float nobody_squared = 100000, their_far_squared = 144;
  float our_clear = 5, our_seconds = 0.3f;
  float forward = 15;                // degrees: such a pass needs its lane
  float lane_half = 30, lane_long = 40, lane_wide = 5;
  float run_lane_beyond = 10, run_lane_wide = 4;
  float back_lane_long = 30, back_lane_wide = 6;
  float carrier_level = 10;
  float pass_lane_beyond = 3, pass_lane_wide = 3;
  float mate_across = 7;             // no team-mate listed before me this near across
};
inline constexpr Numbers kPes{};

}  // namespace pes::open_spot
