// Has the fouled side a real chance if play goes on? PES 2021 counts who is in front of the ball, attackers against defenders, and looks at the way to
// the goal. Lengths in metres, angles in degrees; "forward" is the fouled side's attacking direction along the pitch, -1 or 1.
// Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include "advantage.hpp"

namespace pes::referee {

inline constexpr float kSeenAhead_s = 0.2f;        // the man on the ball, when asking who stands in his way
inline constexpr float kDefenderSeenAhead_s = 0.1f;  // a defender, when asking whether the lane to the goal is free

// Who counts: he is in front of the ball (or a little behind it) and not too far to the side.
bool CountsAsAttacker(Point he, Point ball, float forward, bool is_on_the_ball);
bool CountsAsDefender(Point he, Point ball, float forward);
// A defender in front of the man on the ball, in about the direction of the goal. Both directions as the man on the ball sees them.
bool StandsInTheWay(float direction_of_the_defender, float direction_of_the_goal);

// How much room to either side of his way to the goal has to be free. Far from the goal he is taken to run straight ahead.
bool IsNearGoal(Point ball, float goal_x);
float LaneHalfAngle(bool is_near_goal);
float LaneLooksAt_m(bool already_waved_on);  // defenders farther from him do not count

struct Place {
  Point ball;
  float forward = 1;
  float offside_line = 0;                 // the defenders', along the pitch
  float box_line = 0, box_half_width = 0;  // the penalty area's front, and half its width
};
bool IsTooFarBack(const Place& at);  // no chance, unless an attack of the team's is running
bool IsUpFront(const Place& at);     // near the penalty area, or close to the defenders' line

struct Numbers {
  int attackers = 0, defenders = 0, in_the_way = 0;
};
struct Look {
  Numbers count;
  bool has_man = false;      // somebody is on the ball
  bool is_up_front = false;  // or nobody was in front of the ball, and it was counted around the man
  bool is_lane_free = false;
};
// Up front with nobody in the way: a chance whatever the numbers, and whoever touched the ball last.
bool IsOpen(const Look& look);
// Else the numbers decide. Asked again while the advantage lasts, one defender more is allowed.
bool AreFewEnough(const Look& look, bool clear, bool already_waved_on);

// The last touch must not have been the other side's: a shot or pass, or a dribble with them still on the ball.
enum class Touch { kPassOrShot, kLoose, kDribble, kOther };
Touch KindOfTouch(unsigned pes_number);
bool HasTheBall(Touch touch, bool was_theirs, bool nobody_or_theirs_on_the_ball);

}  // namespace pes::referee
