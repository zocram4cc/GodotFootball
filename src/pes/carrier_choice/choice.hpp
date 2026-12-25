// How the things the man on the ball could do compete: PES's rules. There are no points. What he could do stands in a list, and the first thing that
// no rule forbids is done; a few rules put something else in its place. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include <cstdint>
#include <span>

#include "numbers.hpp"

namespace pes::carrier_choice {

// PES's numbers for the things he thinks of.
enum Kind : int {
  kShoot = 0, kClear = 1, kPassInFrontOfGoal = 2, kPassIntoSpace = 3, kPassForward = 4, kChangeSides = 5, kSafePass = 6, kCross = 7, kEarlyCross = 8, kLongPass = 9,
  kOneTwo = 10, kDribble = 16, kKeeperClears = 18, kKeeperPassesShort = 20, kKeeperPasses = 21, kCoached = 22, kPattern = 23, kKind24 = 24, kNothing = 25
};
// What came of a thought.
enum class Act : int { kNone = 0, kShot = 1, kPass = 2, kDribble = 3, kClearance = 5, kAct7 = 7 };

bool IsPass(int kind);
bool IsShotOrClearance(Act act);

// A ball that comes to him: at a low level only the men with the skill play it first time.
struct FirstTime {
  bool above_his_head = false, has_shot_skill = false, has_pass_skill = false;
};
bool MayPlayFirstTime(Act act, const FirstTime& ball);

// How much room he has where the ball goes: 3 enough, 0 none.
inline constexpr int kEnoughRoom = 3;
struct Opponent {
  float distance = 0, off_the_way = 0;
  bool counts_only_near = false;
};
struct Pressure {
  int room = 3;             // PES's own measure: 0 an opponent is on him, 3 he is free
  float rings[3] = {};      // three distances around him
};
int RoomWith(const Opponent& opponent, const Pressure& pressure, int room, bool in_own_box, const Numbers& n = kPes);

// The most open mate, 0 to 5, among those the nearest opponent does not cover.
struct Mate {
  int openness = 0;
  float from_his_facing = 0, from_the_opponent = 0;
};
int MostOpen(int so_far, const Mate& mate, bool in_own_box, const Numbers& n = kPes);

struct ClearOrPass {
  int room = kEnoughRoom, open_mate = 0;
  bool ball_in_the_air = false, came_from_a_mate = false;
};
bool ClearsAHighBall(const ClearOrPass& at, const Numbers& n = kPes);
bool IsInTrouble(const ClearOrPass& at, const Numbers& n = kPes);

// Whether a pass back to safety goes really back while he himself still goes forward.
struct BackPassAt {
  float from_attack = 0;        // the pass against the attacking direction
  float he_from_course = 0, dribble_from_course = 0;
  bool can_dribble = false;
};
bool GivesUpThroughBall(const BackPassAt& pass, const Numbers& n = kPes);

// Crossing instead of passing or dribbling, for the man with Pinpoint Crossing.
bool PrefersACross(int kind, Act act);

}  // namespace pes::carrier_choice
