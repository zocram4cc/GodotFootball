// Numbers of the rules, each with unit and meaning.
#pragma once
namespace pes::stop_first {

struct Numbers {
  // A pass goes to him (0x1405A7D10)
  float giver_near_squared = 324;      // m^2: how near the ball he is for the giver's look to count
  float giver_faces_him_deg = 45;      // degrees: how far the giver may be turned from him then
  float kick_towards_deg = 25;         // degrees: how near the kick's direction a man counts as meant
  float kick_reach_squared = 400;      // m^2: and how near the giver
  // A pass went short behind him (0x140692810)
  float pass_far_squared = 400;  // m^2: from the ball to where the pass ends
  // At the goal area line (0x14068F600)
  float past_goal_area_m = 1.5f;       // metres past the line: over, whatever else
  int order_to_the_line = 10;          // INF: the team's order kind under which the line is the end
  float short_of_line_ordered_m = 2;   // metres short of the line, under that order
  float short_of_line_m = 3;           // metres short of it, else: only then is the rest asked
  float ball_ahead_m = 0.2f;           // what 0x140A4C720 is asked with first: ball against man
  float ball_barely_behind_m = -0.1f;  // and then
  float faces_from_ball_deg = 22;      // degrees: his course against the way from the ball to his place
  float cone_deg = 50, cone_reach_m = 20;  // an opponent in front of him
  float fan_reach_m = 30;              // metres, of the fan twice as wide as his turn to the ball
  // A pass stops short of him (0x140692A00)
  float ball_behind_him_m = 8;  // what 0x140A4C720 is asked with
  float short_forward_m = 7;    // metres up the pitch the pass goes: no more, and the rule says no
  float long_forward_m = 12;    // metres: this long says yes by itself
  // A long pass he does not run on to (0x140692580)
  float long_pass_squared = 100;  // m^2: from the ball to where the pass ends
  float running_on_deg = 90;      // degrees off his side's attack: more is not running on
  float too_slow_kmh = 10;        // km/h: slower is not running on either
  // Free near the ball (0x14068A730)
  int first_free_run = 29;           // INF: kinds of run 29, 30 and 31
  float free_beyond_margin_m = -7;   // what 0x140A4C9A0 is asked with
  float wide_from_m = 15;            // metres from the middle: this far out he is wide
  float wide_reach_squared = 484;    // m^2 from the ball, out wide
  float inside_across_m = 25;        // metres across from the ball, else
  float inside_along_m = 12;         // metres along from it, or else he is past it
  float free_space_m = 3.2f;         // metres: no opponent nearer (0x140A4E250)
  float past_box_line_m = 2;         // metres past the box line at most
  // Open before goal (0x14068A8C0)
  float past_goal_area_side_m = 2;   // metres wider than the goal area, at most
  float open_beyond_margin_m = -2;   // what 0x140A4C9A0 is asked with
  float place_reach_squared = 729;   // m^2 from the ball to his planned place
  float at_his_feet_squared = 12.25f;  // m^2 of the ball to the man with it
  float pass_cone_deg = 80, pass_cone_reach_m = 6.5f;  // an opponent in the way of the pass
  int markers_asked = 4;             // the opponents nearest him
  float marker_reach_squared = 10.24000072479248f;  // m^2
  float marker_ahead_deg = 82;       // degrees off his side's attack
  // Another runs that depth (0x14068BD90)
  float same_depth_m = 10;             // metres across (z): two places this close are one run
  float walking_kmh_in_m_s = 0.6944444f;  // 2.5 km/h: PES's measure of a man who only stands, for his velocity
  float beyond_margin_m = -4;  // what 0x140A4C9A0 is asked with
  float ticks_of_the_run = 22.5f;      // INF: with the two below, 100 / (fps * 22.5) * 0.8 metres a tick
  float run_metres = 100;
  float run_share = 0.8f;
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::stop_first
