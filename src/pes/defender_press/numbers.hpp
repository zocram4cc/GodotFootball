// The numbers PES 2021 decides with who goes to the man on the ball (0x140531810, 0x140536210, 0x140634470 and what only they call). Metres and degrees.
// Change one here and the defenders press differently: README.md says what each does.
#pragma once

namespace pes::defender_press {

struct Numbers {
  // The first man: he who goes for the ball stays with the carrier.
  struct First {
    float near_the_carrier = 8, already_his_man_adds = 2;
    float ball_is_high = 1.5f, near_the_high_ball = 5;  // under a high ball he may challenge even while something else holds him back
    float keeper_comes_out = 6;                         // so near the ball, nobody else is told anything
  } first;

  // When a second man may come at all.
  struct Second {
    float ball_is_high = 1.5f;           // nor while it lies or flies so high
    // One comes if the first man has the carrier: he is so near, or stands before him on the way to our goal,
    float first_is_there = 2.5f, first_is_away = 14;
    float first_blocks_within = 11, first_blocks_cone = 140;
    float carrier_near_goal_squared = 400;  // 20 m: so near, the way to the goal counts, farther out the straight way back
    float carrier_turned_from_our_goal = 60;  // or if the carrier looks away from our goal: at most so far off the way we attack
    float after_loss_seconds = 4;        // so long after losing the ball everybody helps
    float box_line_adds = 10;            // the ball so near to our box's line, and no wider than the goal area: help is wanted
  } second;

  // Which situation it is.
  struct Situation {
    float at_his_heels = 3, at_a_shooters_heels = 5;  // the nearest man, if he is not the first one, is so near
    float middle_ends_inside_the_box = 5;             // Containment Area "Middle" is the box's width less this on each side, "Wide" all outside it
    float inside_within = 10, inside_cone = 100;      // one of us stands so on the carrier's inner side,
    float behind_within = 15, behind_cone = 90;       // or so at his back: he is shut in
    float pass_seconds = 2;                           // the last pass is not older
    float pass_goes_forward = 70;                     // and goes so straight at our goal
  } situation;

  // Which man it is. The first who fits, from the nearest to the carrier.
  struct Who {
    float within = 10;               // from the carrier
    float within_aggressive = 13, within_tight_marking = 15, within_all_out = 22;
    float already_he_adds = 3;
    float carrier_runs = 5, runs_towards_him = 60;  // km/h, degrees: at the highest level he may then be as far away as above
    float near_enough = 6, near_enough_aggressive = 12;
    float all_out_after_seconds = 5;
    float from_another_side = 50, already_he_from_another_side = 40;  // seen from the carrier, off the first man
    float shut_in_from_another_side = 100;
    float out_of_place = 10, out_of_place_already_he_adds = 5;       // so far in front of his own place he may be
    float new_man_squared = 30.25f;  // 5.5 m: he who played the pass is his man now
  } who;

  // When he may leave the man he marks.
  struct Leaves {
    float to_the_ball_squared = 16;  // 4 m: so near the ball he goes in any case
    float man_near_our_line = 6;     // his man is not farther than this in front of our last line: never
    float man_far_from_our_line = 20, man_up_from_the_ball = 10;  // farther out he may go; between the two only if another one takes over
    float other_behind_the_line = 5, other_cone = 50;             // who stands between that man and our goal, down to so far behind the line
  } leaves;

  // How long he stays.
  struct Stays {
    float at_his_heels_squared = 9;
    float same_side = 45;       // both on one side of the carrier: one is too many
    float seconds = 2;          // then he goes on only
    float first_is_near_squared = 25;  // if the first man is within 5 m of him
    float lets_go_of = 3;       // nearer than this to the carrier he forgets his own man
    float man_straight_behind = 50, man_beside = 55;
  } stays;
};
inline constexpr Numbers kPes;

}  // namespace pes::defender_press
