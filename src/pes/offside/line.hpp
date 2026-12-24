// Where the offside line runs, and who is beyond it when a mate plays the ball. PES measures men from head to toe, arms included.
// "Forward" is a side's attacking direction along the pitch, -1 or 1. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include <span>

namespace pes::offside {

struct Place {
  float x = 0, y = 0, z = 0;  // metres
};
enum class Part { kFeet, kTrunk, kArm, kHand, kToe };  // kFeet: where he stands
struct BodyPoint {
  Part part = Part::kFeet;
  Place at;
};

// How far forward the hindmost surface of a defender is, seen the way his own side attacks.
float Hindmost(std::span<const BodyPoint> man, float forward);
// The line of a side's defenders along the pitch: the last man but one, or the ball if it is behind him. Never past the middle.
float OffsideLine(std::span<const float> hindmost, float half_length, float ball_x, float forward);

enum Degree { kFar = 0, kBeyond = 1, kTight = 2, kLevel = 3, kOnside = 4 };  // over 4 m beyond, over 1 m, less; level is onside
struct Attacker {
  Place foremost;
  Degree degree = kOnside;
};
Attacker MeasureAttacker(std::span<const BodyPoint> man, float line, float forward);

}  // namespace pes::offside
