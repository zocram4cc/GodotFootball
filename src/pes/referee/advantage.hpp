// Advantage, as PES 2021's referee decides it: a foul is pending, the whistle is held for 0.8 s, and in the last third of that time he may wave play
// on. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once

namespace pes::referee {

enum class FoulKind { kOffside = 1, kDirect = 2, kSimulation = 3 };

struct PendingFoul {
  FoulKind kind = FoulKind::kDirect;
  unsigned hold = 0;       // logic frames the whistle is held for this kind of foul
  unsigned hold_left = 0;  // of them, still to come
  bool on_a_diver = false;  // the victim threw himself down, and was fouled all the same
};
// Whether this foul can be waved on at all, and it is time to decide.
bool MayWaveOn(const PendingFoul& foul);

// What has to come of it for a foul this severe to be waved on.
enum class Severity { kPlain = 1, kWarning = 2, kYellow = 3, kRed = 4 };
enum class Asks { kNever, kAnything, kChance, kClearChance };
Asks WhatWavingOnTakes(Severity severity, bool is_penalty, bool is_booked, bool victim_is_down);

// PES's kinds of ball events, as far as the referee tells them apart.
enum class LastBallEvent { kPlayed, kNeutral, kOther };
LastBallEvent KindOfBallEvent(unsigned pes_number);

struct Point {
  float x = 0, z = 0;  // metres: along the pitch, across it
};
struct Chase {
  Point fouled, fouling;    // the man of each side who goes for the ball
  Point ball;               // now
  Point ball_when_touched;  // at the last ball event
  Point ball_expected;      // where PES's players run to meet it
};
// Whether the fouled side gets to the ball no later than the other. A ball on its way counts against the side that fouled.
bool FouledSideIsNearer(const Chase& chase);


// --- While it lasts. The whistle can still come until the time is over.

inline constexpr unsigned kLasts_s = 4;
// The logic frames left after one more: they run twice as fast while the fouled side has the ball, and each pass or shot of theirs costs a second.
unsigned TimeLeft(unsigned left, unsigned ticks_per_second, bool fouled_side_has_it, bool fouled_side_just_played);

struct Race {
  float fouled_to_ball = 0, fouling_to_ball = 0;          // metres, now
  float fouled_to_expected = 0, fouling_to_expected = 0;  // and to where it is expected
};
// Whether the other side is about to win the ball after all. PES does not look while one of these events is the last: 1 to 3, 5 to 7.
bool LooksAtTheRace(unsigned pes_number);
bool OtherSideWinsIt(const Race& race, unsigned left);

// --- The whistle waits a little longer while something may still come of the attack.

struct Attack {
  unsigned since_last_event = 0;  // logic frames
  bool heads_for_goal = false;    // the ball
  bool shot = false;              // the last event is one
  bool about_to_shoot = false;    // the man on the ball
};
bool WhistleWaits(FoulKind kind, int offside_degree, const Attack& attack);

}  // namespace pes::referee
