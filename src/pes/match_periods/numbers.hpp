// The numbers of the clock and the breaks. All are PES's.
#pragma once
#include <cstdint>

namespace pes::match_periods {

inline constexpr float kUnitsPerSecond = 60, kSecondsPerMinute = 60;  // of the match
// PES reads the two lengths from its data (0x142647C64, 0x142647C68); nothing in its translated code writes them.
inline constexpr float kHalf_units = 162000, kExtraHalf_units = 54000;  // 45 and 15 minutes
inline constexpr float kMostAdded_units = 21600;                        // 6 minutes

// A match of one minute on the sofa runs through its two halves of 45 minutes in one minute: 90 match seconds in each second (at speed 1).
inline constexpr float kMatchSecondsPerSecond = 90;

// What a stoppage adds, in shares of its half's weight.
struct AddedFor {
  uint16_t goal = 5, throw_in = 1, goal_kick = 3, corner = 3, free_kick = 3, penalty = 4, change = 3;
};
inline constexpr AddedFor kAddedFor;
inline constexpr uint16_t kWeightOfSecondHalf = 35, kWeightOfOtherHalves = 20;  // so the second half gets nearly twice as much
inline constexpr uint16_t kWeightsPerSecond = 60;

inline constexpr float kStoppedPerFrame_units = 0.5f;  // the clock goes on slowly while play is stopped, and as much is added on

// When the referee whistles, once the time is up (0x14050B9B0).
struct WhistleNumbers {
  uint32_t at_the_latest_s = 60;           // whatever happens
  uint32_t no_attack_s = 4;                // the ball stays out of the last third
  uint32_t after_restart_s = 4;            // INF: not at once when a side plays out of its half
  float clearance_flies_s = 3, clearance_flies_at_most_frames = 250;
  float clearance_is_fought_for_s = 0.8f;  // both sides are there about the same time
  float before_the_box_m = 2;
  uint32_t lost_for_frames = 30;
  float throw_in_before_the_box_m = 8;     // a throw-in nearer to the goal is taken
  uint32_t throw_in_s = 5, corner_s = 10;  // but not if it takes longer
  uint32_t attack_s = 6;
  uint32_t nothing_s = 30;
  float high_ball_m = 1;
  int first_duel_kind = 11, last_duel_kind = 13;  // INF: PES's numbers for a touch in a duel
  int first_kick_kind = 1, last_kick_kind = 3;    // a pass, a cross, a shot
};
inline constexpr WhistleNumbers kWhistle;

}  // namespace pes::match_periods
