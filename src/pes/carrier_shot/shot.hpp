// The decision to shoot: the measures PES weighs. Lengths in metres, angles in degrees, from 0 up unless said otherwise.
// Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include "numbers.hpp"

namespace pes::carrier_shot {

// PES's numbers for the shots; the action that follows reads them.
enum Shot : int { kNoShot = 0, kPlainShot = 1, kChip = 2, kCurledShot = 3, kKnuckleShot = 4, kVolley = 5 };  // INF, the last

float Square(float x);
// 0 up to `from`, 1 from `to` on, evenly in between.
float Rise(float x, float from, float to);

// The band of distances the goal is looked at in: near and far.
struct Band {
  float near = 0, far = 0;
};

// How far he may be turned away from where he aims.
float TurnAllowedClose(float allowed, float distance, float edge, float less_when_far, float far_from);
float TurnAllowedAsPlanned(float distance, const Band& band, bool good_weak_foot, const Numbers& n = kPes);

// From the side, in range: is he good enough for so hard a shot?
struct HardShot {
  float distance = 0, angle = 0, turned = 0;
  Band distances, angles;
  float finishing = 0;
  bool has_shooting_skill = false;
};
bool IsGoodEnough(const HardShot& shot, const Numbers& n = kPes);

// Which plain shot it becomes. The percent is PES's draw for this moment, 0 to 99.
struct Striker {
  bool has_the_ball = false, has_knuckle = false, has_dropping_or_rising = false;
  float turned = 0;
};
Shot PlainShotBecomes(const Striker& he, int percent, const Numbers& n = kPes);
Shot CloseShotBecomes(float ball_height, float distance, int percent, const Numbers& n = kPes);

// How much a place in the goal is worth to him.
float WorthOfPlace(float worth, float turned, const Numbers& n = kPes);
// What a team's level takes off the aim, to one side: 0 at the best level.
float AimError(int level, float half_goal, const Numbers& n = kPes);

}  // namespace pes::carrier_shot
