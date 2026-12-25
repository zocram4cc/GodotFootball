// How the man on the ball sees his passes: the sums. No address of PES's here.
#pragma once
#include "numbers.hpp"

namespace pes::carrier_passes {

float Rise(float x, const Band& band);  // 0 below, 1 above
float Fall(float x, const Band& band);  // the other way round

int OpennessOf(float room, const Numbers& numbers = kPes);  // 0 to 5
int WayOf(float from_attack, const Numbers& numbers = kPes);    // 0 forward, 1 back, 2 across
int SideOfHim(float from_his_facing, const Numbers& numbers = kPes);  // 3 ahead, 4 to the side, 5 behind

struct Passer {
  bool first_time = false, has_one_touch_pass = false;
  float ball_speed = 0, ball_turned = 0;  // of a ball he plays first time
  bool is_marked = false;
  float speed = 0;
  float ball_height = 0;
  float low_pass = 0;
  bool passes_like_the_best = false;
};
float DifficultyOf(const Passer& he, float distance, float from_his_facing, const Numbers& numbers = kPes);

// How much room an opponent leaves a pass, in percent of what he reaches. `along`: how far the ball has come when it passes him; `off`: how far he is
// from its line; `counts`: 0 to 1, how much he counts.
float RoomLeft(float along, float off, float counts, float difficulty, const Numbers& numbers = kPes);

}  // namespace pes::carrier_passes
