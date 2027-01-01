// The numbers of the questions about ways and places that the run stops ask. Values are PES's own, as the program holds them.
#pragma once

namespace pes::run_ways {

struct Numbers {
  // Could he be served? (0x140695110)
  float ranked_squared_least = 60;   // of PES's ranking of the men by the goal: about 7.7 m
  float server_squared_most = 784;   // 28 m, squared, between him and the man who would serve
  float server_turned_deg = 95;      // degrees the server may be turned from where he leads
  // May he go for a cross? (0x1406940F0)
  float short_of_goal_area_m = 3.5f;  // metres short of the goal area's line, at most
  float inside_goal_area_m = 1;       // metres inside the goal area's half width, at least this far out
  float ball_flank_m = -5;            // handed to 0x140A4C9A0
  float ball_ahead_m = 3;             // handed to 0x140A4C720
  float across_from_ball_m = 14;      // metres across the pitch between him and the ball, at least
  float clear_angle_deg = 70;         // no opponent in so wide a sector towards the attack ...
  float clear_m = 7;                  // ... so near
  // Is the crosser's way open? (0x140694EE0)
  float off_the_attack_deg = 85;      // he may not run or look farther from the way of the attack
  float far_angle_deg = 90, far_m = 40;
  float near_angle_deg = 160, near_m = 4.5f;
  float mid_angle_deg = 120, mid_m = 6;
  float wider_angle_deg = 2, wider_m = 0.8f;  // added when asked strictly
  // A place to run on to. (0x140599FF0)
  float ball_near_m = 15, ball_far_m = 40;  // metres from the ball ...
  float gap_m = 10, gap_more_m = 8;         // ... the place is to be so far from him, and so much more with the ball far
  // Where he will be when the ball is played. (0x140594A10)
  float passer_far_squared = 64;  // 8 m, squared, from the passer to the place he would serve
  float turn_free_deg = 65, turn_full_deg = 180, turn_s = 0.15f;  // seconds the passer needs more, turned from that place
  // Paces as seconds for 100 m: they are PES's.
  float sprint_s = 12.9f, run_s = 22.5f, jog_s = 32.7f, walk_s = 72, per_m = 100;
  float keeps_speed_deg = 40, loses_speed_deg = 80;  // turning to his target: all of his speed kept, none of it
  float longest_s = 10;                              // the longest run looked ahead
  float change_s = 0.3f, start_s = 0.15f;            // seconds from one pace to the next, and from walking
  float straight_on_deg = 85, straight_on_s = 0.2f;  // so long he runs straight on, going this near the way of the attack
  float ball_flank_straight_m = -1.2f;               // handed to 0x140A4C9A0
  float margin_m = -0.5f;                            // short of the line, when 0x1405A5400 says so
};

}  // namespace pes::run_ways
