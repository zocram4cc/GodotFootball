// Every number behind the safe pass's choice of a mate. The values are PES 2021's; this is the one place to change them. Lengths in metres, angles in
// degrees, speeds in km/h, times in seconds; openness is PES's 0 (an opponent is in the way) to 5 (wide open).
#pragma once

namespace pes::carrier_safe_pass {

struct FeetNumbers {
  float look_ahead_s = 0.5f;          // he and the nearest opponent are looked at where they will be then
  // Hemmed in: an opponent on him, or little room with so many in his second ring.
  int little_room = 1, hemmed_in_by = 2;
  // The goalkeeper, when the man has not the ball.
  float keeper_ball_within = 15;      // nearer than this, the ball must not be too fast:
  float keeper_ball_kmh = 60;
  float keeper_far = 40;              // farther than this, he must not be so far beyond his side's offside line
  float keeper_beyond_line = 5;
  float keeper_ball_height = 1.5f;    // a ball he meets this high or higher is not given back
  // A mate so near his own goal is not given the ball when the man has not got it (squared metres).
  float own_goal_squared = 225;
  // How far he may turn from where he faces: more the slower he is and the nearer the mate.
  int openness_asks_not_of = 5;       // a mate wide open, nearer than `asks_not_within`, with so many in the first ring is not asked
  int asks_not_with = 2;
  float asks_not_within = 10;
  float slow_kmh = 5, fast_kmh = 25;  // full turn up to the first, none of its share from the second
  float near_m = 10, far_m = 30;      // the same by the mate's distance
  float turn_base = 60, turn_for_slow = 30, turn_for_near = 30, turn_open = 20, turn_wide_open = 30;
  float turn_in_danger = 120, turn_least = 45, turn_most = 135, turn_to_the_keeper = 45;
  // A mate far from the way of the attack.
  float turned_from_attack = 110;     // over this the pass is backwards
  float body_against_attack = 90, body_off_facing = 45;
  // How far the mate may be.
  float nearest = 5, nearest_keeper = 10, farthest = 40;
  float back_turned_far = 100, farthest_back = 15, farthest_keeper_wide_open = 60;
  int openness_back_far = 3;
  int attacking_all_out = 3;          // the team's mode from which only short passes go
  float difficulty = 1;               // a pass harder than this is not played
  float very_near = 5, very_near_mate_kmh = 20;  // nearer than this the mate may not run faster
  // The nearest opponent to where the mate will be.
  float ball_kmh = 80;                // the pace the pass is reckoned with
  float hemmed_off_attack = 50, hemmed_far = 15;  // hemmed in, a farther pass this close to the attack asks nothing of the opponents
  float near_own_goal = 35;           // a mate so near his own goal:
  float reach_near_goal = 10, reach_near_goal_far = 20, reach_else = 3, reach_else_far = 10, reach_part = 0.4f;
  float turning = 80;                 // a pass turned less than this from the attack asks less of the mate
  float room_ahead_over_backwards = 2, room_behind_halfway = 3, room_behind_halfway_keeper = 5;  // metres more room than the man's own
  // Whom he may pass to turning.
  int freer_enough_near = 1;
  float freer_near = 15;
  // The openness asked.
  int open_needed = 3, open_needed_hemmed_ahead = 2, open_needed_keeper = 4;
  // The way to the mate.
  float way_per_distance = 5, way_narrowest = 4, way_widest = 12, way_angle = 220;
  // The way to the goalkeeper, besides.
  float keeper_way_ahead_s = 0.25f, keeper_way_cone = 90, keeper_way_from = 1;
  // Between two mates.
  float dribbler_turned = 130, ball_marked_squared = 9;  // turned from the attack so far, an opponent so near the ball
  float own_goal_near_squared = 1600;
  float same_room = 5;  // two mates whose nearest of the man's own side is this alike in metres count as equally placed
};

inline constexpr FeetNumbers kFeet{};

struct SpaceNumbers {
  // When it is looked at at all: the man is long unpressed (frames of `+0x20` of his pressure, OPEN) with somebody at his feet, or he is far from
  // his own goal and not behind his side's line in his own half.
  float unpressed_s = 3;
  float at_his_feet_squared = 9;        // metres squared, 3 m
  float from_own_goal_squared = 1600;   // metres squared, 40 m (INF: which goal, see space.hpp)
  // The mates, nearest to him first, none farther than this.
  float mate_within_squared = 900;      // 30 m
  float running_kmh = 5;                // from this pace he must run
  float running_off_attack = 70;        // within this of the way of the attack
  // Where he would be sent: his pass into space moved on by this part of its length, the way of the attack.
  float moved_on_part = 0.5f;
  float off_attack = 135;               // that place, seen from the ball, must lie less than this off the attack
  int open_needed = 3;
  float difficulty = 1;
  float turned_from_facing = 60;        // the pass, from where the man faces, at most
  float from_ball_least_squared = 100, from_ball_most_squared = 900;  // 10 to 30 m
  // The way free beyond the place of the pass.
  float way_length = 10, way_angle = 60, way_width = 5, way_ahead_s = 1;
};

inline constexpr SpaceNumbers kSpace{};

}  // namespace pes::carrier_safe_pass
