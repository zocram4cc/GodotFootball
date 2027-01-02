#include "goal_side.hpp"

#include <cmath>

namespace pes::marking_needs {

namespace {

constexpr float kTurn = 6.2831854820251465f, kDegrees = 57.2957763671875f;

float Wrapped(float degrees) {
  if (0.0f > degrees) return degrees + 360.0f;
  if (degrees < 360.0f) return degrees;
  return degrees - 360.0f;
}
// The difference of two headings, the short way round.
float Between(float a, float b) {
  float d = a - b;
  if (std::fabs(d) > 180.0f) d -= (0.0f > d ? -1.0f : 1.0f) * 360.0f;
  return d;
}
float Heading(GoalSideQuestions& q, float dx, float dz) {
  float radians = q.HeadingRadians(dx, dz);
  if (0.0f > radians) radians += kTurn;
  return radians * kDegrees;
}

}  // namespace

float OffTheGoalSide(GoalSideQuestions& q, const Numbers& n, Point man, Point him, float goal_x, bool straight) {
  float to_man = 0.0f;
  if (man.z != him.z || man.x != him.x) to_man = Heading(q, man.x - him.x, man.z - him.z);
  const float ax = him.x - man.x, az = him.z - man.z;
  const float apart = std::sqrt(az * az + ax * ax);
  const float gz = him.z - 0.0f, gx = him.x - goal_x;
  const float from_goal = gz * gz + gx * gx;
  const float to_goal = q.DegreesToGoal();

  float off, allowed;
  if (n.at_goal_m2 > from_goal) {
    off = std::fabs(Between(Wrapped(to_man), to_goal));
    allowed = n.off_at_goal;
  } else {
    float wanted = to_goal, base = n.off_near;
    if (!(n.near_goal_m2 > from_goal) && !straight) {
      // Far out the line is not to the goal's middle but straight down the pitch from where the man is.
      float down = 0.0f;
      if (goal_x != man.x || man.z != man.z) down = Wrapped(Heading(q, goal_x - man.x, man.z - man.z));
      wanted = down;
      base = n.off_far;
    }
    off = std::fabs(Between(Wrapped(to_man), wanted));
    float close = n.close_from_m;
    if (!(n.close_from_m >= apart)) close = apart >= n.close_to_m ? 0.0f : (apart - n.close_to_m) * -1.0f;
    allowed = close * n.off_close_extra + base;
  }
  if (!(off > allowed)) return 0.0f;
  return std::fabs(q.Apart(off, allowed));
}

}  // namespace pes::marking_needs
