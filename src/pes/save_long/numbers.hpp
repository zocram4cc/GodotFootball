// Every number the block question is answered with.
#pragma once

namespace pes::save_long {

struct Numbers {
  // A mate who goes for the ball in my place.
  int mates_asked = 3;                  // of my side's soonest at the ball
  int touch_actions_from = 7, touch_actions = 3;  // what the mate does: action kinds 7, 8 and 9
  float mate_marks_m = 1.5f;            // he is this close to their man
  float same_line_deg = 10.f;           // their man and the mate lie in one direction from me

  // His motions that matter (the action byte of his body).
  int run_up_action = 4, kick_action = 7, aimed_action = 9, loose_action = 10, slide_action = 18;
  float ball_moves = 0.01f;             // the ball's speed on its first frame, PES's unit: below it, it lies
  int strike_delay_divisor = 8;         // a lying ball: he strikes it in a second / this
  int motion_of_kind = 62;              // a motion of mine (PES's number) that reaches further
  int loose_flag_bit = 9;               // of the two flag words of a loose action
  int slide_kind_first = 71, slide_kinds = 2;

  // Am I in the way of his strike: distance from where he strikes and angle off the way it goes.
  float near_m = 3.f, near_deg = 35.f;
  float near_of_kind_m = 4.3f;
  float middle_m = 2.f, middle_deg = 90.f;
  float any_deg = 5.f;                  // and this narrow, at whatever `any` says
  float run_up_near_m = 2.7f, run_up_middle_m = 1.5f, run_up_any_m = 3.4f;

  // A ball he has already let go (the keeper's memory says so).
  float roll_line_deg = 20.f;           // it rolls at me this straight
  float roll_near_straight_m = 3.3f, roll_near_m = 1.8f;
  int roll_frames_divisor = 4;          // foreseen within a second / this
  float roll_deg = 30.f;

  float he_reaches_m = 1.1f;            // the ball when he strikes it is this close to his man

  // How long I have to get there.
  float gift_from = 40.f, gift_full = 99.f, gift_span = 59.f;  // the player gift at +0x16
  float far_from_m = 1.f, far_full_m = 6.f, far_span_m = 5.f;  // my distance to the ball
  float wait_s = 0.27f, far_off_s = 0.2f, least_s = 0.05f;
  float handling_more_s = 0.3f, handling_early_s = 0.1f;
  float kind_toward_deg = 30.f, kind_heading_mps = 0.6944444179534912f, kind_wait_s = 0.25f;
  int always_divisor = 6;               // a second / this is always there
  int old_kind = 2004, new_kinds_from = 2006, new_kinds_early = 5, new_kinds_late = 4;  // the word of my body at +0x18

  // Where.
  float height_share = 0.01f, height_scale = 100.f, height_half_turn = 180.f;
  int height_question = 10;
  int look_ahead_divisor = 8;           // where I am in a second / this
  float inside_box_m = 1.f;
  float post_widened_m = 3.f;
  float cone_least_deg = 20.f, cone_share = 0.5f;
  float off_ball_line_m = 4.f;
  float still_kmh = 8.f, still_far_m = 5.f, far_m = 7.f;
  float high_ball_m = 1.f;
  float facing_him_deg = 90.f;

  // How close to the ball at his strike my run as it is must bring me.
  float reach_m = 3.5f;
  float touch_least_m = 1.7f, touch_gift_less_m = 3.f;
  int frame_cycle = 100;
  float running_kmh = 11.f, running_toward_deg = 45.f, running_reach_m = 4.5f, running_kind_reach_m = 5.5f;
  float crowd_over = 1.f, crowd_off_line_m = 2.f, crowd_reach_m = 10.f;  // what 14057D930 answers: OPEN
  float handling_reach_m = 6.f, new_kind_reach_m = 7.f;
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::save_long
