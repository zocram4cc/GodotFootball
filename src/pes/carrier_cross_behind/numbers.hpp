// Every number of the turn across an opponent's run. The values are PES 2021's. Metres, degrees, seconds, km/h.
#pragma once

namespace pes::carrier_cross_behind {

struct Numbers {
  int skill = 2;                     // he must have it (PES's number of the skill; which: OPEN)
  float ball_low = 0.5f;             // the ball no higher
  float goal_squared = 100;          // 10 m from the goal of 0x14061E7C0 (INF: the one he attacks)
  float pace_m = 100, pace_s = 12.9f;  // he must be slower than this
  float opponents_near_m = 5;
  int opponents_near_most = 1;
  float ball_of_opponent_squared = 12.25f;  // the opponent nearest the ball within 3.5 m of it
  int down_motion = 0x57;            // a motion of the opponent's body that rules it out (OPEN which)
  float opponent_off_course = 100;   // the opponent at most so far off where he is going, seen from him
  float ball_of_him_squared = 2.25f; // he within 1.5 m of the ball
  float ball_low_again = 0.408685952f;
  float running_as_headed = 45;      // he runs within this of his course and of where he faces
  float his_least_kmh = 3;
  float opponent_least_kmh = 10;
  float opponent_runs_as_he_faces = 45;
  float aside_least = 45, aside_most = 100;  // the opponent this far off his course
  float ahead_m = 10;                // both ways are drawn so far
  float ways_apart = 90;             // and their headings must be closer than this
  float meet_squared = 100;          // meeting within 10 m of him
  float opponent_from_the_ball_way = 80;  // the opponent runs within this of the way from the ball to him
  int ball_ahead_part = 12;          // the ball a twelfth of a second on
  float past_him = 10;               // the new bearing is so far off the one from that ball to the opponent
  float off_the_goal = 100;          // and no farther off the bearing to the goal
  // Nobody in the cone that way, from a little beyond the opponent.
  float cone = 45, reach_more = 3, from_more = 0.1f;
  int cone_ahead_part = 3;           // a third of a second on
};

inline constexpr Numbers kPes{};

inline constexpr int kAct = 4, kKind = 14;  // what he answers with (PES's numbers)

}  // namespace pes::carrier_cross_behind
