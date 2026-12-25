// Play is stopped: which restart, for whom, and from where. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once

namespace pes::restart {

enum class Restart { kNone = 0, kKickOff = 1, kThrowIn = 2, kGoalKick = 3, kCorner = 4, kFreeKick = 5, kPenalty = 6, kPeriodEnd = 7 };  // PES's numbers

struct Spot {
  float x = 0, y = 0, z = 0;  // metres: along the pitch, up, across it; the centre is 0
};
struct Field {
  float half_length = 0, half_width = 0;
  float goal_area_line = 0, goal_area_half_width = 0;  // where the goal area begins; to its sides
  float penalty_mark = 0;
};

// Over the goal line without a goal: a goal kick if the side that played it last attacks this end, a corner if it defends it.
Restart OverTheGoalLine(float ball_x, float last_side_attacks);  // -1 or 1

// The corner's taker stands so many degrees around the flag; his step in that direction is 0.9 m.
float CornerAngle(const Spot& ball, bool left_footed);
inline constexpr float kCornerStep_m = 0.9f, kQuarterTurn = 90;
struct Corner {
  bool has_taker = false;
  float step_x = 0, step_z = 0;  // from the flag, metres
};
Spot WhereTheBallWentOut(Restart restart, const Field& field, const Spot& ball, const Corner& corner);

// A foul's place, moved into the pitch; a free kick in the side's own goal area is taken like a goal kick.
Spot WhereTheFoulWas(Restart restart, const Field& field, const Spot& foul, float side_attacks);

}  // namespace pes::restart
