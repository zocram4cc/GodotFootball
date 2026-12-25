// Which of the two teams has the ball. PES asks it once a tick for each of them, and all a team does with or without the ball follows from the answer.
// Lengths in metres, angles in degrees, times in ticks. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include <optional>

#include "numbers.hpp"

namespace pes::ball_owner {

// The last thing that happened to the ball.
struct LastEvent {
  bool is_pass = false, is_shot = false;
  std::optional<int> side;  // of the man who did it
  uint32_t ticks_ago = 0;
};

struct Situation {
  int side = 0;                   // the question is asked for this one
  bool has_the_ball = false;      // so far
  std::optional<int> restarts;    // the ball is dead, and this side will play it
  bool both_reach_it = false;     // each side has a first man at the ball
  std::optional<int> side_of_the_man_on_the_ball;
  LastEvent last;
  bool last_is_not_to_be_read = false;    // INF: a pass of two rare kinds
  bool is_early_and_last_counts = false;  // INF
};
// None: the ball is loose, and the race for it decides.
std::optional<bool> HasTheBallWithoutARace(const Situation& situation, uint32_t ticks_per_second, const Numbers& n = kPes);

// A loose ball goes to a man. May one of the others still get it?
struct Race {
  bool his_side_has_the_ball = false, he_is_the_keeper = false;
  int his_side = 0;
  bool he_plays_it = false;     // his first touch, pass or shot is under way
  float up_the_pitch = 0;       // the ball from the middle, as his side attacks
  float height = 0, height_now = 0;  // INF: PES keeps the ball twice
  LastEvent last;
  float his_ticks = 0;          // until he can be there
  float distance_squared = 0;   // from him to the ball
  float runs_past_him = 0;      // between the way of the ball and the way to him
  float distance = 0;           // as distance_squared, of the ball as the teams see it
  struct {
    bool is_there = false;      // and on the pitch
    float ticks = 0, squared_distance_to_him = 0;
  } first_of_the_others;
  std::optional<float> distance_of_their_man;  // whom the others send to the ball
};
bool IsOpen(const Race& race, uint32_t ticks_per_second, const Numbers& n = kPes);

}  // namespace pes::ball_owner
