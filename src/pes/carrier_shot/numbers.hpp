// Every number behind the decision to shoot. The values are PES 2021's; this is the one place to change them. Lengths in metres, angles in degrees,
// abilities on PES's scale. Where a comment says "squared", PES compares a plain distance with the square of the number, surely by mistake.
// "The lane" is the way from the ball to where he aims; a part of it must be free of opponents.
#pragma once

namespace pes::carrier_shot {

struct Part {
  float times, over;  // divided last, as PES does
};

struct Numbers {
  float head_height = 0.8f;       // the ball is one for the head above this part of his height
  float weak_foot_side = 20;      // with a weak foot under 3 he looks this far to the side of his strong one
  int good_weak_foot = 3;

  // No thought of a shot.
  struct Never {
    float practice_farther_than = 20;      // INF: in the practices
    float ball_farther_than = 20;          // from the goal, while it still comes to him
    float ball_comes_from_behind = 120;    // turned so far away from the goal's side
    float turned_away_farther_out = 70, farther_out = 15, slow_to_turn = 7;  // INF, the last
    float ball_across_him = 60;            // when he runs to meet it: where it comes from, and where he looks for it
    float turned_from_goal = 100;
    float keeps_a_target_nearer_than = 30, but_shoots_nearer_than = 16;  // his plan has a target he can still reach
  } never;

  // He just shoots, whatever is in the way: at the goal (11 m), a ball for the head near it (12 m), or
  struct Always {
    float nearer_than = 20, within_angle = 40;  // with a goalkeeper who is on the ground or busy
  } always;

  // Looking for the shot from outside, the middle shot plan.
  struct Planned {
    int opponents_near = 2;                 // or he is in front of the goal, or close
    float ball_from_him = 0.9f;
    float view_of_goal = 0.1f;              // INF: how much of the goal he sees
    float turned = 50, turned_more_when_near = 30;             // with a weak foot under 3
    float turned_two_footed = 100, turned_more_two_footed = 60;
  } planned;

  // Is he free to take his time? An opponent this near on the side he shoots to, or several around him, and he is not.
  struct Hurried {
    float opponent_nearer_than = 2.5f;  // squared
    float opponent_side = 100;
    unsigned near_him = 2, around_him = 3;  // so many, while the ball still comes to him
  } hurried;

  // In front of the goal.
  struct InFront {
    // Close (18 m, more for a good finisher).
    float turned = 90, turned_less_when_far = 20, far_from = 5;  // less by the goal's own angle; the last metres before the edge of the band
    float keeper_far = 12;                  // from where he aims: he shoots at once
    float first_time_from_side = 70;        // so does the man with First-time Shot when the ball comes from the side
    float hard_pass_kmh = 30, straight_pass = 30, side_pass = 85;  // a hard pass: too straight for a shot, good for a first-time shot
    float goes_nearer_from = 11;            // free, and farther than this: he goes on if the way is open
    float way_looked_at = 8, way_angle = 60, way_width = 2;
    Part lane_close = {1, 2};
    // In range (24 m).
    float keeper_near = 7;                  // nearer to where he aims: only a Long Ranger shoots
    float ball_near = 0.6f;                 // squared
    float turned_in_range = 60;             // less by the goal's own angle
    float half_turn = 180, room_to_swing = 5;  // INF
    Part lane_in_range = {2, 3};
    // Farther.
    float keeper_far_out = 25, ball_far_out = 0.9f;  // squared, the second
    Part lane_far_out = {1, 3};
  } in_front;

  // From the side.
  struct FromTheSide {
    float never_turned = 90;
    float turned = 200, turned_weak_foot = 60;  // the second with a weak foot under 3
    float turned_less_when_far = 20, far_from = 5;
    float waits_farther_than = 15, keeper_near = 5;
    Part lane = {1, 3};
    // In range: he weighs how hard it is against his finishing.
    float keeper_within = 10;               // farther from where he aims than this, or than the shooter is: he shoots
    float ball_near = 0.8f;                 // squared
    float turned_in_range = 60;
    float by_distance = 0.5f, by_angle = 0.5f, by_turn = 0.2f;
    float turn_from = 30, turn_over = 60;
    float finishing_from = 80, finishing_over = 25, for_a_shooting_skill = 15;  // Dropping Shot or Rising Shot
    float ball_far_out = 0.9f, keeper_far_out = 20;  // squared, the first
  } from_the_side;

  // Which shot.
  struct Kind {
    int level_curls = 22, level_chips = 21;  // PES's numbers for what a team's level allows
    float knuckle_turned = 15;
    int knuckle_percent = 10;
    float volley_height = 0.7f, volley_nearer_than = 8;
    int volley_percent = 65;
    float curl_turned = 90;
    float curl_inside_post = 0.6521155834197998f;
    Part curl_height = {2, 3};  // of the goal's
    float chip_turned = 60, chip_farther_than = 10, chip_opponent = 8, chip_keeper = 8, chip_keeper_off_his_line = 9;
    int chip_depth = 2;
  } kind;

  // Where he aims: at the better of two places, one towards each post.
  struct Aim {
    float inside_post = 0.217371866106987f, part_of_goal = 0.75f, height = 0.5f;
    float over_the_line_from = 3, over_the_line = 1;  // so near the line he aims behind it
    int level_without_error = 6;            // below, both places move to one side, a third of half the goal at level 0
    float lane_angle = 60, lane_width = 1, lane_ahead_s = 0.4f;
    float keeper_ahead_s = 0.2f, keeper_farther_than = 2;
    Part lane = {2, 3};
    float for_a_free_lane = 0.3f;
    float turned_from = 60, turned_to = 135;  // from here on a place counts less, down to nothing
  } aim;

  struct {
    float angle = 3, width = 10;            // INF: how PES looks along a lane
  } lane;
};

inline constexpr Numbers kPes;

}  // namespace pes::carrier_shot
