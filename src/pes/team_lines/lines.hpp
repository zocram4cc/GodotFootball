// Where the three lines of a team belong along the pitch: the back line, the midfield and the forwards. PES reckons it twice, for the team without the
// ball and for the team with it, by turns, one a logic frame; who has the ball only decides which of the two the men follow.
// Metres in the team's own frame: 0 is the halfway line, more is nearer to the opponents' goal. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include <cstdint>
#include <optional>
#include <span>

#include "../restart/restart.hpp"
#include "numbers.hpp"

namespace pes::team_lines {

using restart::Restart;

struct Line {
  float front, rear;
  float Depth() const { return front - rear; }
};
struct Lines {
  Line defenders, midfielders, forwards;
};
// How much of the depth the coach drew within each line is kept; 0 is flat.
struct DepthKept {
  float defenders, midfielders, forwards;
};

enum class DefensiveStyle { kFrontlinePressure = 0, kAllOutDefence = 1 };

// What the coach has set.
struct Coach {
  int attack_level;    // 0 all back, 2 normal, 4 all forward
  int defensive_line;  // 1 to 10
  int compactness;     // 1 to 10
  DefensiveStyle defensive_style;
  bool swarms_the_box, gegenpress;  // defensive instructions, while they are on
  bool fluid_formation;             // INF
};

struct Pitch {  // metres from the halfway line
  float goal_line, goal_area, box, penalty_spot;
  float circle_radius;
};

struct Team {
  float direction;  // of its attack along the pitch, 1 or -1
  Coach coach;
  Pitch pitch;
  Lines drawn;      // the formation as the coach drew it
  Line whole_team;  // its foremost and rearmost man
  int com_level;    // INF: 0 weakest; 4 and above play the normal length
  bool raises_its_line;         // INF, what sets it is unknown
  bool everybody_back;          // the lowest attack level
  bool chases_the_game;         // for a second and more it presses all over the pitch, INF
  bool has_a_presser;           // a man is sent to the ball
  bool springs_the_trap;        // INF: the offside trap a player calls for
  float trap_line;              // the back line when it was called
  std::optional<float> line_by_hand;  // INF: 0 to 1, a way of play in which the player sets the line
  float offside_line;                 // the line the opponents are offside behind, as it is now
  float back_line_now;                // as last set, without the ball
  float opponents_offside_line;       // the same of theirs, in this team's frame
  float opponents_rearmost;           // the place of theirs the back line keeps from at a corner, INF
  float opponents_back_line;          // theirs with the ball, in their own frame
  float opponents_line_on_the_pitch;  // theirs without the ball, along the pitch, not in anybody's frame
};

struct Man {
  bool ours;
  float turned_from_our_goal;  // degrees between his look and the way to our goal
};

struct Ball {
  float x;                    // in play the ball; at a dead ball the place the team lines up by (0x1405F95A0)
  float seen_x, from_middle;  // the ball itself, and its distance from the middle of the pitch
  float speed_mPerS, turned_from_our_goal;  // degrees between its way and the way to our goal
  std::optional<Man> owner;    // he has it
  std::optional<Man> next_man; // INF: he is about to have it, or had it last
  std::optional<Man> chaser;   // the man the opponents sent for it
};

struct FreeKick {
  float ten_metres_on;       // ten metres from the spot towards our goal
  bool line_falls_to_goal;   // it is against us, the taker is about to strike, and nothing keeps our line up
};

struct Moment {
  bool in_play;
  Restart restart;        // the one being taken, or the last
  float spot;             // where from
  bool is_corner;         // a corner is being taken, or a free kick from the corner
  bool restart_running;   // INF, +0x11D4 is not 0
  bool restart_step_two;  // INF, it is 2
  bool short_goal_kick, short_free_kick;
  bool long_goal_kick;      // the kind is 0; PES asks this and short (1) separately
  bool goal_kick_was_last;  // nobody has touched the ball since a goal kick
  FreeKick free_kick;                        // while one is taken
  std::optional<float> rearmost_outfielder;   // of the team without the ball, at a throw-in
  std::optional<float> rearmost_in_throw_in;  // where the rearmost man who takes part in the own throw-in is sent
  Ball ball;
  float frames_per_second;
  uint32_t since_kick_off;  // logic frames; the highest number when the last restart was no kick-off

  bool Taking(Restart r) const { return !in_play && restart == r; }
};

struct CoveringMan {
  enum Of { kDefender = 0, kMidfielder = 1, kForward = 2 } line;
  float x, covers_x;  // where he is, and the place he covers
};

// Returns where ball and coach alone would put the back line, before anything corrects it.
float StandWithoutTheBall(Lines& lines, DepthKept& kept, const Team& team, const Moment& now, const Tuning& tuning);
void StandWithTheBall(Lines& lines, DepthKept& kept, const Team& team, const Moment& now, const Tuning& tuning);

// The back line and the midfield drop with a man who covers behind them.
void DropWithTheCoveringMan(Lines& lines, std::span<const CoveringMan> covering, float back_line_now, const Pitch& pitch, const Tuning& tuning);

// How many of the midfielders are back at the rear of their line: 100 for each, of three at most.
float MidfieldersBack(std::span<const float> midfielders, float rear);
// The back line steps up when they are not.
void StepUpBehindTheMidfield(Lines& lines, float midfielders_back, const Tuning& tuning);

}  // namespace pes::team_lines
