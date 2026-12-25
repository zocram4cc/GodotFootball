// Who of the defenders goes to the man on the ball: PES's rules. One man faces him, a second may come to help; nobody is chosen by points. Nothing here
// knows PES's memory; pes_adapter.cpp does.
#pragma once
#include "numbers.hpp"

namespace pes::defender_press {

// Why the second man comes; PES keeps it with him.
enum Reason : int { kNoReason = 0, kAfterAPass = 1, kShutIn = 4, kAtHisHeels = 5, kSandwiches = 6, kHelps = 7 };
enum Line : int { kDefence = 0, kMidfield = 1, kAttack = 2, kNoLine = 3 };

// He who goes for the ball, seen against the man who has it.
struct Chaser {
  float to_the_carrier_squared = 0;
  bool already_his_man = false;
  bool is_out_of_it = false;     // on the ground, hurt, just beaten
  bool is_on_the_ball = false;   // he dribbles, traps or kicks, or is close under a high ball
  bool waits = false;
  bool guards_the_goal = false;  // he stands between the carrier and his own goal
  bool keeper_had_it = false;    // the last touch was a save (INF)
};
bool StaysWithTheCarrier(const Chaser& he, const Numbers& numbers = kPes);

// What makes a team throw everything at the ball.
struct Will {
  int level = 0;                 // of the team, 0 to 6
  int attack_level = 0;          // -1 to 4
  bool gegenpress = false;       // ordered, or the ball was lost less than 4 s ago
  bool most_aggressive = false;
  bool chases_the_game = false;  // it is late and they are behind
  bool long_enough = false;      // for more than 5 s now
};

// How near to the carrier a second man must be to be called.
struct Reach {
  float from_the_carrier = 0;
  bool already_he = false;
  bool tight_marking = false;       // the carrier is to be marked tightly, or all go forward
  bool carrier_runs_at_him = false; // counts at the highest level only
  bool is_past_the_carrier = false; // farther from our goal than the carrier: he comes from behind
};
bool IsInReach(const Reach& at, const Will& will, Reason reason, const Numbers& numbers = kPes);

// The line the second man must come from: the one in front of the first man's.
Line LineOfTheSecond(Line first, bool help_is_wanted);
// Whom the line lets go when the carrier is shut in.
bool LineMayGo(Line line, const Will& will, bool has_track_back);

}  // namespace pes::defender_press
