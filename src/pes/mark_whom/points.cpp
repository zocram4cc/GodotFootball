// One rule for each part of PES's sum, in PES's order of float operations.
#include <cmath>

#include "points.hpp"

namespace pes::mark_whom {
namespace {

// 0 up to `from`, 1 from `to`, between them (x - from) / per.
float Rises(float x, float from, float to, float per) {
  if (from >= x) return 0.0f;
  if (x >= to) return 1.0f;
  return (x - from) / per;
}

// 1 up to `from`, 0 from `to`, a straight line between.
float Falls(float x, float from, float to) {
  if (from >= x) return 1.0f;
  if (x >= to) return 0.0f;
  return (x - to) / (from - to);
}

float ForKeepingHim(const Numbers& n, const Manner& manner, const Man& man, float points) {
  if (!man.marked_him_before) return points;
  points += !manner.asked13 && man.line != 2 ? n.had_him : n.had_him_less;
  if (manner.asked11 || manner.asked14) points += n.had_him_asked;
  return points;
}

// The three steps of the way's price when the opponent is urgent, by how near he is to the goal he attacks.
struct Steps {
  float first, second, third;
  float first_points, third_points, second_points;
};

Steps UrgentSteps(const Opponent& him, float reach) {
  const float dx = him.goal_x - him.x, dz = 0.0f - him.z;
  const float to_goal_squared = dx * dx + dz * dz;
  if (225.0f > to_goal_squared)  // within 15 m
    return {Rises(reach, 0, 15, 15), Rises(reach, 15, 30, 15), Rises(reach, 30, 120, 90), 15, 15, 14};
  if (400.0f > to_goal_squared)  // within 20 m
    return {Rises(reach, 0, 30, 30), Rises(reach, 30, 60, 30), Rises(reach, 60, 120, 60), 10, 15, 18};
  return {Rises(reach, 0, 15, 15), Rises(reach, 15, 60, 45), Rises(reach, 60, 120, 60), 5, 10, 8};
}

// The longer his way to the opponent, the fewer points; what counts as long depends on the team's manner.
float ForTheWay(const Numbers& n, const Opponent& him, const Manner& manner, const Man& man, float points) {
  const float reach = man.reach;
  if (reach == 0.0f) return points;
  points -= n.any_way;
  if (manner.fight) {
    points -= Rises(reach, 25, 60, 35) * 14.0f;
    points -= Rises(reach, 60, 120, 60) * 15.0f;
  } else if (manner.urgent) {
    const Steps s = UrgentSteps(him, reach);
    points -= s.first_points * s.first;
    points -= s.third_points * s.third;
    points -= s.second_points * s.second;
  } else if (manner.asked14) {
    points -= Rises(reach, 15, 60, 45) * 8.0f;
    points -= Rises(reach, 60, 120, 60) * 10.0f;
  } else {
    // The farther the opponent is from the analysis' point, the less the way costs.
    const float twice = him.far_from_point + him.far_from_point;
    float near = 4.0f - twice, far = 10.0f - twice;
    if (man.other_may) {
      near += 2.0f;
      far += 5.0f;
    }
    points -= near * Rises(reach, 0, 15, 15);
    points -= near * Rises(reach, 15, 40, 25);
    points -= far * Rises(reach, 40, 120, 80);
  }
  return points;
}

float ForBeingHeld(const Numbers& n, const Man& man, float points) {
  if (man.busy) points -= n.busy;
  return points;
}

// Level with the opponent lengthwise and with a formation place near him; points off for being aside of him.
float ForBeingLevel(const Numbers& n, const Opponent& him, const Manner& manner, const Man& man, float points) {
  const float along = std::fabs(him.x - man.x);
  const float level = manner.urgent || manner.asked14 ? Rises(along, 2, 5, 3) : Rises(along, 3, 8, 5);
  const float shift = level * 5.0f;
  const float from = shift + 3.0f, to = shift + 8.0f;
  const float aside = Rises(std::fabs(him.z - man.z), from, to, to - from);
  if (manner.fight) return points;
  float angle;
  if (manner.urgent || manner.asked14)
    angle = Falls(along, 5, 40);
  else
    angle = Falls(along, 5, 60);
  const float place = Falls(man.place_gap, n.place_near_m, n.place_far_m);
  const float off = aside * n.off_lane_points;
  float level_points = place * angle * n.level_points;
  level_points += points;
  level_points -= off;
  return level_points;
}

// Points off (yes, off) for standing well round the opponent on the far side of his way to goal.
float ForTheGoalSide(const Numbers& n, const Opponent& him, const Manner& manner, const Man& man, float points) {
  const float side = 0.0f > man.goal_side ? -1.0f : 1.0f;
  if (him.wideness == side) return points;
  if (!(std::fabs(man.bearing) > n.goal_side_bearing_deg) || !(std::fabs(man.off_goal) > n.goal_side_angle_deg) || manner.asked13)
    return points;
  const float turned = Rises(std::fabs(man.goal_side), 25, 60, 10);  // up to 3.5, PES divides by 10
  const float off_goal = Rises(std::fabs(man.off_goal), 30, 45, 15);
  const float aside = std::fabs(him.z - man.z);
  float lane = Rises(aside, 2, 5, 3), weight = 3.0f;
  if (man.line != 2 && (manner.urgent || manner.asked14)) {
    lane = Rises(aside, 1, 3, 2);
    weight = 6.0f;
  }
  float off = off_goal * turned;
  off *= lane;
  off *= weight;
  return points - off;
}

}  // namespace

float Points(const Numbers& n, const Opponent& him, const Manner& manner, const Man& man) {
  float points = 0.0f;
  points = ForKeepingHim(n, manner, man, points);
  points = ForTheWay(n, him, manner, man, points);
  points = ForBeingHeld(n, man, points);
  points = ForBeingLevel(n, him, manner, man, points);
  points = ForTheGoalSide(n, him, manner, man, points);
  return points;
}

}  // namespace pes::mark_whom
