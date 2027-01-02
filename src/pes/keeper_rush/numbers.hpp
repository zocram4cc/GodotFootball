// The numbers PES 2021 decides with whether the goalkeeper comes out (0x142115100 with 0x142115620 and 0x1421162C0). Metres, degrees, seconds.
// Change one here and he comes out differently: README.md says what each does.
#pragma once

namespace pes::keeper_rush {

struct Numbers {
  // An opponent has the ball.
  struct AtTheMan {
    // Once he is on his way he goes on more easily.
    float already_degrees_add = 10, already_squared_adds = 12.25f;
    // A shot is on its way to his feet.
    float shot_from_squared = 36, not_beside_him = 15, ball_comes_at_him = 30, stands_in_the_way = 10;
    float trap_near_squared = 25;
    // A pass or cross: he reads it by GK Awareness, 0 at 40 and 1 at 99, and stays if it goes past him.
    float reads_from = 40, reads_fully = 99;
    float reads_in_last_seconds = 0.25f, reads_after_seconds = 0.5f, reads_after_seconds_best = 0.17f, pass_goes_past = 40;
    float line_adds = 3;                 // the box's line this much farther out, if the man looks away from the goal
    float faces_the_goal = 120;
    float side_angle = 48, side_angle_offensive = 43;  // the goal so far to his side: he comes from the byline
    float offensive_width_less = 3;      // of half the box's width, for an Offensive Goalkeeper
    float unsure_turn = 10, place_turn_adds = 5;       // times 1 less a 99th of GK Awareness, and 10 on top
    float first_by_seconds = 0.3f, opponent_later_than = 1, opponent_later_than_offensive = 1.1f;
    float wide_from_seconds = 1, wide_to_seconds = 2, wide_offensive = 0.25f, wide_adds = 1;
    float looks_ahead_seconds = 1.1f;
    float nearer_than_share = 0.22f;     // of the square of the way from the man to the goal: he is there in half the way
    float turned_adds = 10;
  } at_the_man;

  // Nobody has it.
  struct AtTheBall {
    float not_after_seconds = 3.3f;
    float already_lead = 0.65f;          // on his way he takes his own time for so much shorter
    float past_the_post = 0.8f, past_the_post_already = 1.2f, wide_of_the_field = 1;
    float behind_the_goal = 3, over_the_bar = 1.5f, beside_the_post = 0.5f, ball_radius = 0.108685933f;
    float goes_out_seconds = 4, goes_out_near_goal = 0.5f;  // the ball goes past the goal: only with so much time before all others
    float goal_area_adds = 1;
    // A high ball, for his hands.
    float hands_later = 1.3f, box_less = 1, first_later_in_the_goal_area = 1.3f;
    float mate_before_seconds = 0.5f, mate_before_seconds_corner = 0.6f, already_seconds = 3;
    float runs_from_seconds = 1.5f;
    // A low one: how much sooner than the opponent he must be. 1.3 a Defensive Goalkeeper, 1.1 an Offensive one.
    float sooner = 1.2f, sooner_defensive = 1.3f, sooner_offensive = 1.1f, already_seconds_sooner = 0.71f, already_seconds_near = 0.4f;
    float must_come_seconds = 1.2f, must_come_seconds_goal_area = 0.8f, must_come_factor = 1.1f, on_target_adds = 0.5f;
    float out_ours_adds = 2, out_already_adds = 3;
    float wide_seconds = 1.5f, wide_lead = 1.6f;
    float straight_at_him = 10, place_same_squared = 0.01f;
    float first_of_two_seconds = 1;
    // A team-mate is near it too.
    float mate_ahead_seconds = 0.5f, mate_ahead_far_out = 1.5f, mate_ahead_far_out_offensive = 2, box_line_adds = 2;
    float mate_later_seconds = 1.2f, mate_later_seconds_defensive = 1.5f, mate_later_seconds_offensive = 0.8f, mate_in_the_box = 2;
    float leaves_out_to_defensive = 3, leaves_out_to_offensive = -5;
    float sure_seconds = 0.5f, sprints_from_seconds = 2;
  } at_the_ball;
};
inline constexpr Numbers kPes;

}  // namespace pes::keeper_rush
