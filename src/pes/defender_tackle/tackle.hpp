// Whether a defender tackles, and whether he slides: PES's rules. No luck and no points: every question that is answered with no ends it. Nothing here
// knows PES's memory; pes_adapter.cpp does.
#pragma once
#include "numbers.hpp"

namespace pes::defender_tackle {

// What makes a man bold.
struct Temper {
  bool is_destroyer = false;       // his playing style
  bool most_aggressive = false;    // his team's defending
  bool pressuring_aggressive = false;  // the team's tactic
  bool tight_marking = false;      // ordered for the man he marks
  bool chases_the_game = false;
  bool is_tired = false;
  bool flag_b8a2 = false;          // of his team, meaning not known
  bool is_booked = false;
};
int TackleBoldness(const Temper& temper);  // 0 to 2
int SlideBoldness(const Temper& temper);   // 0 to 3

// How much of the carrier's touch is still to come: 1 as it begins and without one, 0 when it is over. As the angle whose sine PES takes.
float TouchToCome(float frame, float contact_frame);

// How long before the kick his foot must be there.
int FramesNeeded(int motion_frames, int boldness, int fps, const Numbers& numbers = kPes);
int KindOfReach(float distance, const Numbers& numbers = kPes);  // 0 near, 1 middle, 2 far

// He is so much nearer to the ball that he simply takes it.
bool TakesItWithoutATackle(float turned, float his_distance_squared, float mine_squared, const Numbers& numbers = kPes);

// The slowest a man of this boldness slides, towards the ball.
float SlideSpeed(int boldness, const Numbers& numbers = kPes);
float SlideReach(int boldness, const Numbers& numbers = kPes);

}  // namespace pes::defender_tackle
