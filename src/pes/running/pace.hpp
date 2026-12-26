// How fast a man runs, as PES 2021 has it: how fast he can, how fast he is told to, what holds him back, and how quickly he gets there. Everything is
// reckoned in "pace" (numbers.hpp). Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::running {

enum class Gait : int32_t { kNone = -1, kWalk, kJog, kRun, kSprint };

// --- What he is able to

// Speed is his ability, breath in percent.
float HighestPace(float body, float speed, int breath, const Numbers& = kPes);

// How nimble he is, 0 to 1, by an ability (Acceleration, for some turns Defensive Awareness) and the breath he has.
float Nimbleness(float ability, int breath, const Numbers& = kPes);

struct Legs {
  float highest_pace;
  float nimbleness;
  bool brakes_gently;
};
// Seconds from one pace to another.
float SecondsToChange(float wanted, float now, const Legs& legs, float ticks_per_second, const Numbers& = kPes);
float PaceAfterATick(float wanted, float now, const Legs& legs, float ticks_per_second, const Numbers& = kPes);

// --- Pace, speed and gait

// `may_stroll`: far from the ball he may go slower than the slowest walk.
float PaceOfSpeed(float speed_kmh, float body, bool may_stroll, const Numbers& = kPes);
float SpeedOfPace_mPerS(float pace, float body, const Numbers& = kPes);
float PaceOfGait(Gait gait, bool may_stroll, const Numbers& = kPes);
Gait GaitOfPace(float pace, const Numbers& = kPes);
// Which of the four motions of a style stands for the mixture he runs with.
int MotionOfPace(float pace, const Numbers& = kPes);
// The pace he counts as having while he changes from one gait to the next.
float SettledPace(float pace, float speed_kmh, float highest_pace, const Numbers& = kPes);

// --- What holds him back

float PaceInATurn(float pace, float turn, const Numbers& = kPes);

// An opponent who runs shoulder to shoulder with him, where both will be in a moment.
struct Shoulder {
  float distance;
  float angle;  // between the way he looks and the way to the opponent
  float his_strength, opponents_strength;
};
float PaceBesideAStrongerMan(float pace, const Shoulder& shoulder, const Numbers& = kPes);

// What he runs for.
enum class Errand {
  kAllOut,    // the goalkeeper, everybody while an attack runs, and who has the skill "All Out", like Usain Bolt
  kBusy,      // he has the ball or is to get it, goes to the man who has it, covers a mate, or is steered by a pad
  kAttacks,   // any other man of the side with the ball
  kDefends,   // and of the side without
  kOfficial,
};
// Of his highest pace.
float ShareHeRunsWith(Errand errand, float defensive_awareness, float energy, const Numbers& = kPes);

// A man he touches, seen from him.
struct Touched {
  float aside, ahead;
  float comes_away_kmh;  // along the way he looks; below 0 he runs into him
};
float PaceBehindTouched(float pace, const Touched& man, const Numbers& = kPes);

// --- How fast the motions between two runs are played

float PlayingAStep(float body, const Numbers& = kPes);
float PlayingATurn(float body, float nimbleness, const Numbers& = kPes);

}  // namespace pes::running
