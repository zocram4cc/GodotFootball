// When the goalkeeper leaves his goal: PES's rules. No luck and no points. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include "numbers.hpp"

namespace pes::keeper_rush {

enum class Style { kOffensive, kDefensive, kNone };  // his playing style

// 0 at `low`, 1 at `high`, straight between.
float Share(float value, float low, float high);
float Between(float share, float at_none, float at_all);  // in PES's order of steps

// When he can read a pass by looking at the kicker: in the last frames before the ball is hit, and not at once.
struct Reading {
  int last_frames, after_frames;
};
Reading ReadsAPass(float awareness, float fps, const Numbers& numbers = kPes);

// The goal lies to the side of a man at the byline.
bool ComesFromTheSide(float bearing_of_the_goal, Style style, const Numbers& numbers = kPes);
// How much later than this the opponent must be at the ball before he comes far to the side for it.
float WideAfter(float his_own_time, float opponent_later_than, float fps, Style style, const Numbers& numbers = kPes);

// So much sooner than the opponent he must be at a low ball.
float Sooner(Style style, const Numbers& numbers = kPes);
// He and a team-mate can both get it: how long he waits for the mate, and how much later the mate may be.
struct WithAMate {
  float ahead, later;
};
WithAMate SharesWithAMate(Style style, bool ball_in_the_box, bool far_out, float fps, const Numbers& numbers = kPes);
// Nearer to the goal line than this he leaves the ball to the mate.
float LeavesItFrom(float box_line, Style style, const Numbers& numbers = kPes);

}  // namespace pes::keeper_rush
