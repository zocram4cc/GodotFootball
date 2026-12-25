// Where a man lays the ball with his first touch, when it is there, and when he is free to do the next thing. Lengths in metres, times in PES's ticks or sixtieths of a second.
// Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include <cstdint>
#include <optional>

#include "numbers.hpp"

namespace pes::trap_target {

enum class Gait { kStands, kRuns, kDashes, kOther };

// Multiplies a length, then holds it between two others.
struct Stretch {
  float ratio, min, max;
};

// The values of trap.o.
struct Tuning {
  float ahead[3][3];         // [Gait before the touch][Gait after it]
  float ahead_for_a_kick[3]; // [Gait after it]
  Stretch dash, burst;
  bool by_speed;             // instead of `ahead`: one length for all. Off in PES
  float by_speed_ahead, by_speed_dash, by_speed_burst;
};

struct Trap {
  int motion = 0;
  Gait before = Gait::kOther, after = Gait::kOther;
  bool dash_is_ordered = false;  // more than `after` may say: the motion only runs on
  bool burst_is_ordered = false;
  bool kick_waits = false;       // a pass or shot is already ordered
  bool is_case_14 = false, is_of_band_1 = false;  // unknown: what PES tells apart by Plan::unknown_6C and unknown_70
};
// How far ahead of him the ball is to go, for a man of 1.80 m.
float Ahead(const Trap& trap, const Tuning& tuning, const Numbers& n = kPes);

// The ball has reached that place so long after the motion's end.
struct Playing {
  int length = 0, played = 0;  // ticks of the motion
  float speed = 1;             // 1: as recorded, 0: it stands still
};
float TicksToTarget(const Playing& motion, int32_t after_60ths, float ticks_per_second);

// When a motion lets him go by its own data.
struct Release {
  int from = 0;                  // below 1: it does not say
  std::optional<int> last_touch; // of the ball
};
bool BindsHimToItsEnd(int motion, int released_from);

// How much longer than the motion asks the touch binds a man: with the poorest control all of `at_most`, never beyond `limit` after the touch.
struct Binding {
  int32_t at_most_60ths = 0, limit_60ths = 0;
  float control = 0;  // 0 to 1
};
int FreeFrom(const Release& release, const Binding& binding, float ticks_per_second);

}  // namespace pes::trap_target
