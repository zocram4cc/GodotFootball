// How far a man stands from the goal side of an opponent, in degrees beyond what is allowed there (0x140526430).
#pragma once
#include "numbers.hpp"

namespace pes::marking_needs {

struct Point {
  float x, z;
};

struct GoalSideQuestions {
  virtual float HeadingRadians(float dx, float dz) = 0;  // 0x140A92D40
  virtual float DegreesToGoal() = 0;                     // 0x140439E50 from him to our goal
  virtual float Apart(float a, float b) = 0;             // 0x14043A0A0
};

// `man` is ours, `him` the opponent, `goal_x` our goal line. `straight` asks the near rule at any distance.
float OffTheGoalSide(GoalSideQuestions& q, const Numbers& n, Point man, Point him, float goal_x, bool straight);

}  // namespace pes::marking_needs
