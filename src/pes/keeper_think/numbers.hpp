// Every number of the goalkeeper's think. The values are PES 2021's; this is the one place to change them.
#pragma once

namespace pes::keeper_think {

struct Numbers {
  float skill_from = 50, skill_to = 99;  // his rating (card +0x16) counts from nothing to full over this range
  float reach_margin_m = 3;              // how far outside the goal a shot may pass and still be his business ...
  float reach_margin_by_skill_m = 1.5f;  // ... less so much for the best
  float above_the_bar_m = 0.5f;          // and above it, plus half the margin
  int ticks_looked_ahead = 249;          // how far the ball's flight is followed
  float deflected_at_least_m = 20;       // OPEN: of the last event's +0x50 vector, its x

  float ready_s = 0.5f;                  // the mark that he is ready is dropped when the ball is so long in coming (INF)
  float run_to_the_ball_from_m = 3;      // the ball's target farther than this from him, and from where he heads ...
  float heads_elsewhere_m = 1;           // ... than this: the man PES expects to get it is looked at

  // The man about to shoot.
  float shoots_from_within_m = 15;       // a man whose motion is not the shot itself must be this near the goal ...
  float aims_within_deg = 45;            // ... and face it within this, and it must lie within this of the way to goal
  float far_shot_m = 20, and_he_beyond_m = 7;  // from beyond the first, with the keeper beyond the second: no
  double soonest_ticks_of_fps = 6;       // his touch is at least this fraction of a second away (fps / this)
  int latest_ticks_per_48 = 27;          // and at most fps * 27 / 48 - fps / 8, later for a skilled keeper
  float ball_reach_low_m = 6.5f, ball_reach_pressing_m = 7.5f, ball_reach_away_from_place_m = 9.5f;
  float away_from_his_place_m = 0.7f;
  float shooter_at_180cm_m = 10;         // the table of 0x140A6D400, entry 10 (INF the height a ball can be struck at)
  float usual_height_cm = 180;
  float ball_farthest_m = 30;
  float faces_it_deg = 50, moves_with_it_deg = 60;
  float off_goalward_from_deg = 90, off_goalward_to_deg = 160;  // the wider the shot's line is from the ball's goalward one ...
  float cone_divisor = 3, cone_divisor_more = 1.7f;             // ... the narrower the cone that counts: the goal's angle over 3 to 4.7
  float cone_least_deg = 2, cone_most_deg = 10;
  float set_himself_within_m = 15;       // he sets himself when the shot's line lies in the cone and the ball is this near
  float near_his_place_m = 0.85f;        // or, near where he heads, when his own place lies in it
};

inline constexpr Numbers kPes;

}  // namespace pes::keeper_think
