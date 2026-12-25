// Whom the man on the ball passes forward to: the sums. No address of PES's here.
#pragma once
#include "numbers.hpp"

namespace pes::carrier_forward {

float Signed(float angle);  // to between -180 and 180

struct Ways {
  float to_mate, attack, his;  // bearings
};
bool IsWorthALook(float squared_distance, const Ways& ways, bool plays_short, const Numbers& numbers = kPes);

int OpennessNeeded(int attack, float from_attack, bool in_own_half, const Numbers& numbers = kPes);

struct Receiver {
  float distance, turned_from_ball, speed;
  int marked_by;
  bool is_stuck;  // INF: in an action that keeps him from taking it
};
bool CanTakeIt(const Receiver& mate, const Numbers& numbers = kPes);

struct Passer {
  bool has_the_ball, has_one_touch_pass, has_time;
  int low_pass;
};
float TurnAllowed(const Passer& he, float distance, const Numbers& numbers = kPes);
float TurnAllowedIntoSpace(const Passer& he, float distance_from_him, float speed, const Numbers& numbers = kPes);

float RoomForAHighBall(float distance, const Numbers& numbers = kPes);

}  // namespace pes::carrier_forward
