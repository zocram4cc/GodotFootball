// Where each man of the team without the ball belongs: his depth within his line and his place across the pitch. The lines themselves come from team_lines
// and line_width. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include <optional>
#include <span>

#include "numbers.hpp"

namespace pes::line_places {

enum LineOf { kDefenders = 0, kMidfielders = 1, kForwards = 2, kLines = 3 };

// The edges of a line along the pitch.
struct Edges {
  float front, rear;
};
struct Lines {
  Edges line[kLines];
};

// --- The lines before the men are placed

struct Ball {
  float x, z;                      // in the team's own frame
  float reference_x, reference_z;  // the same as the lines have it: at a dead ball the place the team lines up by
};

// The men of a line where they are, along the pitch in the team's frame: on average, none farther than some metres from `line` counting.
float WhereTheMenAre(std::span<const float> men, float line);
// The lines never ask the back line to drop faster than its men do: all three move up with them.
void StayWithTheMen(Lines& lines, float defenders_are, float ball_goes_to, bool by_hand);
void PushUp(Lines& lines, float back_line, float ball_x);
// `looks_away`: degrees between the look of the man on the ball and his attack.
void Deepen(Lines& lines, float back_line, float ball_x, float box, float looks_away);

// --- The men

struct Drawn {  // how far a line reaches as the coach drew it
  float front, rear, left, right;
};
struct Place {
  float x, z;
};

struct Man {
  LineOf line;
  int index, men;     // from the left, of how many
  float left, right;  // how far their line reaches
  Place drawn;        // his own place in the drawing
  std::optional<Place> drawn_at_his_index;  // fluid formations: the place drawn for his line's man of the same number from the left
  bool counter_target, leads_the_line, is_full_back;
  bool is_outermost, is_outermost_near_ball;
  bool IsInside() const { return index != 0 && index < men - 1; }
};

struct Team {
  int attack_level;    // 0 all back, 2 normal, 4 all forward
  bool back_line_made_anew;  // from the men who are back, whatever their place in the formation
  float offside_line;  // the opponents are offside behind it
  float circle_radius, touch_line;
  Drawn drawn[kLines];
  float drawn_rear;    // of the whole formation
  float stretch;       // metres on the pitch for a metre drawn
};

// The foremost depth within the midfield and the forwards, to which a fluid formation is fitted.
struct Foremost {
  float midfielders, forwards;
};
Foremost ForemostOf(std::span<const Man> men, const Lines& lines, const Team& team, const Ball& ball);

Place PlaceOf(const Man& man, const Lines& lines, const Foremost& foremost, const Team& team, const Ball& ball, const Tuning& tuning);

}  // namespace pes::line_places
