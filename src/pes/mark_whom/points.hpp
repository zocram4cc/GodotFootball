// The points one of two possible markers gets for one opponent (0x14052A820). Higher is better.
#pragma once
#include "numbers.hpp"

namespace pes::mark_whom {

// What holds for both men being compared.
struct Opponent {
  float x, z;             // where he is now
  float goal_x;           // the goal he attacks (z = 0)
  float far_from_point;   // 0..1, his distance to the analysis' point
  float wideness;         // 0x1404F6700 of the angle between his team's way and his bearing to goal, OPEN
};

// The team's questions (0x140A63950 and the like), the same for both men.
struct Manner {
  bool asked11, asked13, asked14;
  bool fight;             // team record +0xC12A, OPEN
  bool urgent;            // 0x14052C440 about the opponent, as the passes call it
};

struct Man {
  bool marked_him_before;  // the record says he marked this opponent last time
  int line;               // of the formation, 0 the back line
  float x, z;             // where he will be a sixth of a second from now
  float place_gap;        // m: from his formation place to where the opponent will be
  float reach;            // 0x140526430: how far his way to the opponent is (0 = on him)
  float bearing;          // deg: from the opponent to him
  float goal_side;        // deg: angle from the opponent's goal bearing to `bearing`
  float off_goal;         // deg: the same the other way round
  bool other_may;         // 0x140622490 about the OTHER man of the two (PES hands them crosswise)
  bool busy;              // in an action that holds him
};

float Points(const Numbers& n, const Opponent& him, const Manner& manner, const Man& man);

}  // namespace pes::mark_whom
