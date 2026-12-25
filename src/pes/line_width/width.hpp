// How wide each line of a team stands, and how far it moves over to the ball's side. Metres across the pitch from its middle; everything is reckoned with
// the ball on the minus side and turned round afterwards when it is on the other. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include <span>

#include "../restart/restart.hpp"
#include "numbers.hpp"

namespace pes::line_width {

using restart::Restart;

struct Across {
  float left, right;
};
inline Across TurnedRound(Across a) { return {-a.right, -a.left}; }

struct Pitch {
  float box;                               // metres from the halfway line
  float goal_area_side, box_side, touch_line;  // metres from the middle
};

struct Team {
  int attack_level;  // 0 all back, 2 normal, 4 all forward
  int compactness;   // 1 to 10
  int com_level;     // INF: 0 weakest
  bool swarms_the_box;
  bool fluid_formation;  // INF
  int defenders;         // men in the back line
  float back_line;       // along the pitch, from the halfway line towards the opponents
};

struct Moment {
  bool in_play;
  Restart restart;         // the one being taken, or the last
  bool is_corner;          // a corner, or a free kick from there
  bool against_a_penalty;
  bool just_kicked_off;
  float ball_x, ball_from_middle;

  bool Taking(Restart r) const { return !in_play && restart == r; }
};

float WiderByCompactness(int compactness, const Tuning& tuning);

// `men` stand in the line.
Across BackLineWithoutTheBall(int men, const Team& team, const Moment& now, const Pitch& pitch, const Tuning& tuning);
Across MidfieldWithoutTheBall(int men, const Team& team, const Moment& now, const Pitch& pitch, const Tuning& tuning);
Across ForwardsWithoutTheBall(int men, Across drawn, const Team& team, const Moment& now, const Pitch& pitch, const Tuning& tuning);

// The lines as drawn, drawn over to the ball; with the ball they also come in as it nears the opponents' box.
struct AsDrawn {
  float half;                 // of the line's width as drawn
  float wider;                // by Compactness
  bool with_the_ball;
  float ball_x, ball_from_middle;
};
Across BackLineWithTheBall(const AsDrawn& line, const Pitch& pitch);
Across MidfieldAsDrawn(const AsDrawn& line, const Pitch& pitch);
Across ForwardsAsDrawn(const AsDrawn& line, const Pitch& pitch);

}  // namespace pes::line_width
