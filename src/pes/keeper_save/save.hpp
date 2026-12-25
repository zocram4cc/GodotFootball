// What the goalkeeper does with his hands: PES's rules. No luck in them. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include "numbers.hpp"

namespace pes::keeper_save {

enum class Hands { kCatch, kPunch, kPushAway };

struct Ball {
  float speed = 0;       // km/h, where he meets it
  float catching = 0;    // his ability, 0 to 1
  float from_the_kick = 0;  // metres he stands from where it was played
  float easier = 1;      // for a ball straight at him
};
Hands HandsFor(const Ball& ball, const Numbers& numbers = kPes);

// How much faster a ball he holds, coming straight at him below his reach: by how far it was played from and how squarely he faces it.
float Easier(float from_the_kick, float off_his_front, const Numbers& numbers = kPes);
// He runs one way and the ball is on the other.
bool RunsTheWrongWay(float facing, float runs, float to_the_ball, const Numbers& numbers = kPes);
// Frames after the kick in which he only pushes the ball away.
int ThinksFor(float catching, float fps, const Numbers& numbers = kPes);

}  // namespace pes::keeper_save
