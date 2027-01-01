// The restart kicks' numbers, as PES has them in its program, and the names of what a thought answers. All times are in seconds.
#pragma once

#include <cstdint>

namespace pes::restart_kicks {

struct Numbers {
  static constexpr int kTeamSize = 11, kNoMan = 21;  // a man's number is 0 to 21; anything above is nobody

  // kick-off
  float kick_off_wait_s = 0.5f;           // s before he plays it
  float back_from_the_spot = -15.f;       // m along the pitch from the centre spot, times his side's direction: he looks for the mate nearest to it
  float nearest_to_start = 10000.f;       // m (or m2, as the distance measure answers): no mate farther than this is taken

  // goal kick: each is the time one step lasts
  float goal_kick_look_s = 1.f, goal_kick_first_s = 0.5f, goal_kick_wait_s = 3.f, goal_kick_second_s = 0.5f;
  float goal_kick_rounding = 0.5f;        // added before the ticks are cut to a whole number
  float unhurried_below = 0.3f;           // OPEN: senses +0x18 under this makes him wait

  // penalty
  float penalty_wait_s = 1.f;

  // throw-in
  float throw_hurried_s = 3.f;            // s after which the next mates in line will do
  float throw_to_a_caller_s = 1.5f;       // s before he throws to the man who was chosen
  float throw_give_up_s = 3.f, throw_give_up_called_s = 2.f;  // s he waits for a free mate; shorter when he is called on

  // corner
  uint32_t short_in_100_build_up_short = 50, short_in_100_build_up_long = 10;  // of 100, by the tick of the corner
  int coming_short_motion = 45;           // motion +0x5D0 of a mate who comes for the short corner (INF)
  float short_wait_s = 2.f, short_wait_someone_comes_s = 7.f;
  float short_mate_within_squared = 900.f;  // m2
  int short_pass_open = 4;                // the pass to his feet has to be rated this high
  float short_danger_per_rating = 0.5f, short_danger_least = 2.f, short_danger_most = 6.f;  // m an opponent has to keep from the mate
  float rounding = 0.5f;
  float cross_wait_s = 3.5f, give_up_s = 5.f;
  float high_beyond_m = 15.f;             // a pass longer than this goes high

  // free kick
  float free_wait_s = 3.f;                // s before he does anything
  int free_thoughts_at_least = 2;
  float long_range_squared = 900.f;       // m2: beyond 30 m a man with skill 8 tries it
  int skill_long_range = 8, long_range_power_below = 40;
  int skill_free_kick = 7, attribute_a = 26, attribute_a_from = 85, attribute_b = 33, attribute_b_from = 80;  // OPEN which attributes
  uint32_t touch_in_100 = 20;             // of 100, by the match's tick: the two-man free kick starts with a touch
  float aim_z_long = -0.5f, aim_z_placed = -0.699999988f;  // share of the goal's width (field +8), away from the keeper
  float aim_height_share = 2.f, aim_height_of = 3.f;       // two thirds of field +0xC
  float cross_if_ball_beyond_m = 3.f;     // from field +0x1C: how far out the ball has to lie for a cross
  float half = 0.5f;
  float short_unless_tick_below = 32.f;   // OPEN: match +0x14B8; a side that builds up short looks for a short free mate from this on
  float free_mate_within_squared = 900.f;  // m2
  float free_mate_ahead_margin = 5.f;     // OPEN unit: 14061E7C0's measure, the mate may exceed the taker by this
  float clear_of_him_squared = 225.f;     // m2, now and in half a second
  float free_look_s = 4.f, free_look_called_s = 2.f, free_patience_s = 2.f;
  uint32_t ball_codes = 1u << 0 | 1u << 3 | 1u << 22;  // OPEN: the second number of 140A84F20's answer
  int free_pass_open = 2;
  float interception_at_most = 60.f;      // 140481B00's measure (OPEN unit)
};

inline constexpr Numbers kNumbers{};

enum Act { kShot = 1, kPassTo = 2, kTurnAway = 3, kTouchForTheSecond = 4, kHoldTheThrow = 8, kCallShort = 10, kAct11 = 11 };  // 3, 4, 8, 10, 11 INF
enum PassHow { kFeet = 0, kLofted = 1, kIntoTheCross = 2 };

// Seconds of the match as PES cuts them to ticks: `ticks_per_s` is what 0x141E532D0 answers.
inline uint32_t Whole(float ticks) { return uint32_t(int64_t(ticks)); }

}  // namespace pes::restart_kicks
