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

}  // namespace pes::referee
