// Every number of the searches for who may make a chance run. Metres, degrees and seconds; "ahead" is toward the goal the side attacks.
#pragma once

namespace pes::chance_search {

struct Numbers {
  // The wide man on the outside (0x1406087A0).
  float touchline_strip_m = 5.0f;        // he stands at most so far in from the touchline
  float outside_shadow_m = -4.0f;        // he may not be past their line moved by so much
  float outside_depth_from_m = 12.0f;    // from so far short of the goal line the ball's depth starts to count,
  float outside_depth_full_m = 2.0f;     // and counts in full from so far short of it
  float outside_ball_wide_m = 6.0f;      // the ball may be so much farther from the touchline at full depth than at none
  float outside_overtake_m = 20.0f;      // level with or ahead of the ball, the run counts only with the ball this near their goal line

  // The one the last touch was for (0x140608AC0).
  float touch_fresh_s = 0.5f;
  float near_ball_squared = 400.0f, beside_ball_squared = 25.0f;  // 20 m and 5 m from the ball
  float last_third_m = 12.0f;            // the ball this near their goal line or nearer; short of it no such run
  float wide_line_slack_m = -10.0f;      // against their line, asked of the ball
  float ahead_of_ball_m = 1.5f;          // he is at most so far beyond the ball
  float box_clear_m = 2.0f;              // he stays this far outside the pitch's +0x14 across
  float deep_from_m = 17.0f, deep_past_m = 2.0f;  // he is between so far short of their goal line and so far past it
  float ball_off_heading_deg = 20.0f;    // the ball lies at least so far off straight ahead of him

  // The man behind the one on the ball, in the middle (0x140609350).
  float ahead_s = 0.3f;                  // the man on the ball is looked at where he will be
  float deep_line_m = 3.5f, deep_line_slack_m = -5.0f;
  float middle_m = 7.5f;                 // that place is at most so far from the middle
  float beside_across_m = 9.0f, beside_along_max_m = 7.5f, beside_along_min_m = 1.0f;
  float ball_high_m = 0.8f;
  float slow_step = 0.6944444f;           // per second; handed to 0x140458740 over the frame rate
  float facing_own_deg = 70.0f;          // the man on the ball goes and faces toward his own side of it
  int least_level = 2;                   // 0x140A58320 answers more than this
  float way_length_m = 80.0f, way_width_m = 20.0f;
  float offside_margin_m = 80.0f;        // the most 0x14059A1F0 may answer
  float target_across_m = 5.0f;          // the run's aim: so far across from that place, on his side
  float crowd_along_m = 4.0f, crowd_across_m = 6.0f;  // no other team mate is this near that place

  // Who the last look bars (0x140609E60).
  float too_near_ball_squared = 100.0f;
  float look_ahead_m = 10.0f;
  float turned_away_deg = 45.0f;
  float ball_far_squared = 484.0f;       // 22 m

  // The target man (0x1406046B0).
  float level_with_ball_m = 12.0f;
  float far_from_ball_squared = 324.0f;  // 18 m
  float shadow_m = -6.5f;
  float short_of_goal_m = 15.0f;
  float target_ball_ahead_m = 3.0f;
  float ball_off_target_deg = 65.0f;
  float opponent_limit = 20.833334f;       // handed to 0x14069CD40, per opponent

  // The goal poacher while nobody has the ball (0x140604490).
  float poach_ball_line_m = -12.0f;
  float poach_least_ahead_m = 12.0f;
  float poach_bearing_deg = 45.0f;

  // The man pulling away who now goes (0x140606860).
  float pulled_away_s = 0.3f;
  float pull_shadow_m = -2.5f;
  float pull_off_middle_m = 6.0f;
  float pull_from_m = 12.0f, pull_past_m = 5.0f;  // between so far short of their goal line and so far past it
  float pull_ball_across_m = 4.0f;
  float pull_ball_off_deg = 15.0f, pull_goal_off_deg = 24.0f;
  float pull_carrier_squared = 324.0f;   // 18 m
  float pull_carrier_facing_deg = 65.0f;
  float pull_way_m = 100.0f;
  float line_end_m = 10000.0f;           // half the length of the line his way is cut with
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::chance_search
