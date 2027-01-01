// The numbers behind the questions about a free way.
#pragma once
#include <cstdint>

namespace pes::lanes {

struct Numbers {
  // Who stands in a way (men_in_the_way.hpp).
  float turned_back_degrees = 180.0f;   // degrees: from the way's direction to straight back
  float full_circle_degrees = 360.0f;   // degrees
  float cone_share = 0.5f;              // of the way's opening: the half on one side
  float cone_margin_degrees = 10.0f;    // degrees added to that half
  float cone_least_degrees = 90.0f;     // degrees: never asked narrower than this of an opponent
  uint32_t side_size = 11;              // men of a side
  uint32_t last_man = 21;               // the highest index of a man on the pitch
  uint32_t list_size = 11;              // entries the list holds
  uint32_t nobody = 255;                // index: no man

  // Whether an opponent can cut a ball (cut_the_ball.hpp).
  float behind_the_ball_m = 0.5f;       // m: further behind the ball than this he cannot
  float same_bearing_degrees = 20.0f;   // degrees: our man and the place, seen from the ball
  float man_near_way_m = 0.7f;          // m off the way, on one side of it: our man counts as on it
  float beside_our_man_m = 1.5f;        // m: an opponent closer than this to our man's offset is shut out by him
  float run_pace = 17.7f;               // OPEN: divides `run_scale` into the metres off the way an opponent covers per second
  float run_scale = 100.0f;             // OPEN
  float body_m = 0.6f;                  // m: added to what he covers
  float surely_cuts_m = 0.5f;           // m off the way: this close he cuts however short the time

  // Where a run along a path ends up (along_path.hpp).
  float standing_km_h = 1.0f;           // km/h: a pace not above this goes nowhere

  // Which parts of the pitch a place lies in (pitch_parts.hpp).
  float channel_depth_m = 8.0f;         // m before the penalty area's front line: where the deep part of a flank begins
  float flank_from_m = 12.0f;           // m from the halfway line: where the flank short of that begins

  // Who is up with the ball (up_with_the_ball.hpp). "Behind" and "ahead" are along the given direction of play.
  float back_man_behind_m = 1.5f;       // m behind the ball: as far back as this, the first listed man marks the line
  float line_most_behind_m = 7.0f;      // m: the line is taken no further behind the ball than this
  float near_ball_behind_m = 5.0f;      // m behind the ball: nearer than this a man counts
  float ahead_of_line_m = 12.0f;        // m ahead of the line: this far ahead of it he counts too
  float never_behind_m = 12.0f;         // m behind the ball: further back a man never counts
  float most_across_m = 52.0f;          // m across from the ball

  // Putting two lists of men in order (rank_lists.hpp).
  uint32_t no_place = 10;               // the place noted for a man in neither list

  // Whether one opponent alone watches a place (only_him_near.hpp).
  uint32_t least_level = 100;           // from this level byte up the answer is no, OPEN what it counts
  float others_clear_m2 = 25.0f;        // m2: 5 m over the ground, no other opponent closer
  float furthest_m2 = 1000000.0f;       // m2: the nearest is looked for within 1 km

  // Ticks before a man takes part again (reaction_ticks.hpp).
  float near_m2 = 196.0f;               // m2: 14 m from the ball
  float far_m2 = 676.0f;                // m2: 26 m
  float reaction_near_s = 0.28f;        // s
  float reaction_middle_s = 0.4f;       // s
  float reaction_far_s = 0.6f;          // s
  float reaction_extra_s = 0.1f;        // s: on every count
  int action_turning = 4;               // OPEN: the record's action bytes
  int action_counted = 7;               // OPEN
  int action_with_ball = 40;            // OPEN
  int state_timed_a = 5;                // OPEN: states of the man that run out
  int state_timed_b = 7;                // OPEN
  float state_most_s = 10.0f;           // s
  float state_other_s = 0.3f;           // s
  float turned_away_degrees = 140.0f;   // degrees: turned further than this, the count is doubled
  float turn_far_m2 = 4.0f;             // m2
  float meeting_speed = 12.9f;          // OPEN: the unit 0x14043C430 takes
  float meeting_short_m = 2.0f;         // m
  float ball_share = 0.8f;              // of the ball's speed
  float km_h_per_mps = 3.6f;
  float moving_ball_km_h = 18.0f;       // km/h
  float speed_gap_km_h = 4.0f;          // km/h: the ball this much faster than the man
  float speed_gap_full_km_h = 15.0f;    // km/h: the gap from which the whole addition counts
  float late_extra_s = 0.2f;            // s

  // A place for a man out wide near the other goal line (wide_place.hpp).
  float short_of_area_m = 10.0f;        // m before the penalty area's front line: from there on
  float past_half_width_m = 4.0f;       // m: the ball no further across than the goal area's half width and this
  float man_from_ball_across_m = 12.0f;  // m
  float man_behind_ball_m = -6.0f;      // m: OPEN, what 0x140A4C720 compares with it
  float man_from_ball_m2 = 324.0f;      // m2: 18 m
  float apart_from_him_m = 7.5f;        // m across from the one named
  float apart_least_m = 9.0f;           // m
  float most_from_ball_across_m = 11.0f;  // m
  float round_degrees = 360.0f;         // degrees: any side
  float place_clear_m = 8.0f;           // m
  float way_cone_degrees = 40.0f;       // degrees
  float way_beyond_m = 5.0f;            // m past the place
  int order_byte_a = 95;                // OPEN: passed to 0x14059ED10
  int order_byte_b = 2;                 // OPEN

  // Meeting a ball in a penalty area (meet_in_area.hpp).
  uint32_t last_ball_tick = 250;        // ticks of the ball's forecast
  float past_area_line_m = 0.5f;        // m beyond the area's front line
  float high_share = 1.8f;              // times the man's size: the lower bound when only high balls are asked for
  float size_unit = 180.0f;             // what the man's size byte is divided by (cm, OPEN)
  int height_kind = 2;                  // OPEN: what 0x140A6D400 is asked
  int touch_action = 57;                // OPEN: passed to 0x1405912D0

  // A mate near the ball (mate_near_ball.hpp).
  uint32_t first_marked_kind = 3;       // OPEN: this kind and the next
  float most_ahead_m = 4.0f;            // m along the direction of play
  float mate_from_ball_m2 = 324.0f;     // m2: 18 m

  // Within the span of marked places (in_marked_span.hpp).
  float beyond_narrow_m = 5.0f;         // m past the side's line
  float beyond_wide_m = 7.0f;           // m
  float margin_narrow_m = 3.0f;         // m across
  float margin_wide_m = 5.0f;           // m
  float span_start_m = 100000.0f;       // m: before any marked place

  // A run past a mate (run_ahead_of_ball.hpp).
  float run_across_m = 15.0f;           // m from the ball
  float run_along_marked_m = 10.0f;     // m
  float run_along_m = 14.0f;            // m
  float ball_behind_end_m = -15.0f;     // m: the margin 0x140A4C720 takes
  float run_from_ball_m2 = 169.0f;      // m2: 13 m
  float clearly_behind_m = 4.5f;        // m: margin for 0x140A4C720
  float barely_behind_m = 2.0f;         // m
  float same_way_degrees = 110.0f;      // degrees
  float between_degrees = 48.0f;        // degrees
  float room_back_m = -7.0f;            // m: passed to 0x140A4C9A0
  float held_cone_degrees = 140.0f;     // degrees
  float held_reach_m = 10.0f;           // m
  float beside_m = 1.0f;                // m along
  float beside_cone_degrees = 80.0f;    // degrees
  float beside_reach_m = 20.0f;         // m
  float beside_across_m = 2.0f;         // m
  float mate_least_km_h = 10.0f;        // km/h
  float mate_turned_degrees = 70.0f;    // degrees
  float listed_near = 36.0f;            // OPEN unit: the list's value
  float listed_across_m = 3.0f;         // m
  float listed_behind_m = -0.5f;        // m: margin for 0x140A4C720
  float blocks_degrees = 25.0f;         // degrees

  // A wide place (wide_target.hpp).
  float wide_margin_a_m = -4.0f;        // m: passed to 0x1405951B0
  float wide_margin_b_m = -2.5f;        // m
  float share_from_m = 10.0f;           // m across from the ball
  float share_full_m = 26.0f;           // m
  float share_per_m = 0.0625f;          // 1 over the 16 m between
  float share_degrees = 25.0f;          // degrees taken off `turned_degrees`
  float turned_degrees = 65.0f;         // degrees
  float near_b_m2 = 196.0f;             // m2
  float nearest_b_m2 = 30.25f;          // m2
  float little_turned_degrees = 35.0f;  // degrees
  float far_a_m2 = 576.0f;              // m2
  float on_bearing_degrees = 22.0f;     // degrees
  float ahead_cone_degrees = 120.0f;    // degrees
  float ahead_reach_m = 40.0f;          // m
  float outside_ball_m = 2.0f;          // m
  float from_target_across_m = 4.0f;    // m
  float target_turned_degrees = 50.0f;  // degrees
  float inside_line_m = 6.0f;           // m inside the touch line
  uint32_t kind_lasts_s = 2;            // s

  // Pushing a line back (line_drop.hpp).
  float fully_forward_degrees = 60.0f;  // degrees: off his side's way forward, up to which the whole push counts
  float not_forward_degrees = 120.0f;   // degrees: from which none does
  float line_ramp_m = 5.0f;             // m before the area's line: the push grows with the ball from here
  float line_drop_m = 5.0f;             // m
  float deep_share = 0.5f;              // of the push, for a line already as deep as the area's

  // A man's place relative to the ball (stretched_man.hpp). "Out" is across the pitch, positive towards the ball's touch line.
  float out_from_m = -35.0f;            // m
  float out_full_from_m = -30.0f;       // m
  float out_full_to_m = -3.0f;          // m
  float out_to_m = 3.0f;                // m
  float wide_from_m = 10.0f;            // m: the ball across from the middle
  float wide_full_m = 20.0f;            // m
  float close_full_m = 30.0f;           // m from the ball
  float close_none_m = 40.0f;           // m
  uint32_t count_asked = 5;             // OPEN: what 0x140A62180 is asked

  // Near a holder with room (near_free_holder.hpp).
  int32_t first_late_kind = 7;          // OPEN
  float ball_not_past_m = 20.0f;        // m past the halfway line, the side's way
  float holder_margin_m = -17.0f;       // m: passed to 0x140A4C720 and 0x140A4C9A0
  float near_holder_m2 = 100.0f;        // m2: 10 m
  float holder_forward_degrees = 85.0f;  // degrees
  float holder_cone_degrees = 90.0f;    // degrees
  float holder_clear_m = 4.5f;          // m

  // A wide man near the ball (wide_near_ball.hpp).
  float outer_than_ball_m = 5.0f;       // m
  float let_through_m2 = 64.0f;         // m2: 8 m

  // Two men in range (man_in_range.hpp).
  float range_margin_m = 5.0f;          // m

  // A run's point (run_point.hpp).
  float run_deep_before_m = 10.0f;      // m before the area's front line
  float run_deep_after_m = 2.0f;        // m past it
  float run_heading_degrees = 270.0f;   // degrees
  float percent = 100.0f;
  float run_longer_m = 3.0f;            // m
  float run_ball_across_m = 5.0f;       // m beyond the goal area's half width
  float run_near_m2 = 25.0f;            // m2: OPEN unit of 0x1404C8E60
  uint32_t run_possession_s = 6;        // s
  float run_off_from_degrees = 40.0f;   // degrees
  float run_off_full_degrees = 75.0f;   // degrees
  float run_inside_m = 5.0f;            // m inside the touch line
  float run_flank_from_m = 10.0f;       // m from the middle
  uint32_t run_numbers = 187;           // PES's tuning record

  // Filling a man's next action (start_action.hpp).
  float turn_too_far_degrees = 100.0f;  // degrees: a target further round than this drops the value of +0x5CC
  float target_reach = 5.0f;            // OPEN unit: passed to 0x140470EB0

  // A man's step (man_step.hpp).
  float ball_look_s = 0.2f;             // s ahead on the ball's forecast
  float step_per_speed = 28.0f;         // times the man's speed, as 0x140A6C6D0 gives it
  float longest_step_m = 2.4f;          // m
  uint32_t out_of_range_answer = 5;     // OPEN: the answer when they are not
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::lanes
