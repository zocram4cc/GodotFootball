// What ends a run without the ball: the rule PES's chance, counter, second-line and line-break runs share, asked of one man every time his run is
// looked at. No address of PES's here: the match is asked through Match (pes_adapter.cpp). Most of its questions are still PES's own rules (Reason).
#pragma once
#include <cstdint>

#include "../ball_flight/pes_memory.hpp"
#include "../runs/runs.hpp"

namespace pes::run_stop {

using ball_flight::Vec3;

inline constexpr uint32_t kPlayers = 22;  // a man's number from here on: nobody

// The rules still PES's own, by what they ask. Each name is a short label from one reading of its code: INF, both what it tests and what PES means
// by it, until the rule is written by hand (stop_list has the written ones, with their tests in its README.md).
// "keeps": yes means he goes on. All others: yes means the run is over.
enum class Reason {
  // The man on the ball is about to play him.
  kAboutToPlayHim,             // keeps
  kLongBallToHim,              // keeps
  kPassGoesToHim,
  // Where he is.
  kAtTheGoalAreaLine,
  kAnotherRunsThatDepth,
  kSupportStillNeeded,         // no: the run is over
  // The pass of the last second.
  kPassWentShortBehindHim,
  kPassStopsShortOfHim,
  kLongPassHeIsNotRunningOnTo,
  // Far from the man on the ball.
  kFreeNearTheBall,            // keeps
  kOpenBeforeGoal,             // keeps; takes whether a ball to him is cut off
  kCrossOnItsWay,              // keeps
  kManOnTheBallIsFree,         // keeps
  kRunningBesideTheBall,       // keeps
  // The man on the ball has turned from him.
  kBallTurnedAwayBehindHim,
  kTheyGoDifferentWays,
  kBallTurnsBack,
  kDownOrHurt,
  // A counter run's company, and the ball's way to him.
  kMateCanTakeThePass,         // of another man: can he take part
  kNoWayToHisPlace,
  kPassWouldBeCutOut,
  // The last list, in PES's order.
  kCrossNeedsMen,
  kStraightBeyondTheBall,
  kManOnTheBallLooksElsewhere,
  kOpponentRunsWithHim,
  kAnotherIsTheNearerChoice,
  kTeamMateCrowdsHim,
  kNextToTheBallOutWide,
  kPassGoesAcrossAway,
  kBallLevelWithHim,
  kInTheWayToGoal,
  kWayFromTheBallIsShut,
  kWideOfABallInTheMiddle,
  kWrongSideForTheCross,
  kPlaceWiderThanTheBall,
  kStandingInCover,
  kOpenForTheSquarePass,
  kCoveredAheadOfTheBall,
  kWaitedBehindAShutWay,       // takes whether a ball to him is cut off
  kOutWideWhenTheBallIsReached,
  kAnotherCounterRunnerHasIt,
  kDribblerSprintsAway,         // takes whether a ball to him is cut off
  kWaitedTooLongShutOff,       // takes whether a ball to him is cut off
  kTooFarFromTheBall,          // takes the registry of the runs
  kNoCrossCanReachHim,
  kRunningWideOfTheBox,
  kTikiTakaCallsHimBack,
  kSecondLineRunSpent,
  kSecondLineRunPastTheLine,
  kNotNeededForTheCross,
  kNoCrossComing,              // takes whether his order holds him
  kAnotherChanceRunnerHasIt,
  kChanceRunTooLate,
  kPassWillNotReachHim,
  kAnotherFreeForTheKick,
  kAnotherChanceRunOnHisSide,
  kAnotherChanceRunNearer,
  kPlaceOffTheCross,
  kNoAngleToBeFound,
  kBehindATeamMateOutWide,
  kTeamMateStandsBetween,
  kCrossCannotReachHim,
  kPlaceAcrossTheGoal,
  kOverlapTakesTheRoom,
  kTooCloseBeyondTheBall,
  kAnotherHasJustPlayedIt,
  kBackPostRunOver,
};

// The motion of a man's body and the frames of it: where it is and where the foot meets the ball.
struct Kick {
  int motion, frame, contact;
};

// The last thing that happened to the ball.
struct Touch {
  int kind;     // 1 to 3 and 16 are passes and shots as PES counts them
  int sub;      // of a kind 3: 3 and 4 wait like a through ball
  int ticks_ago;
};

// An order's own words about the man it was given to (team +0x26C, one a man).
struct Order {
  int kind;
  bool holds;   // INF: PES's flag that goes with an order he must see through
  bool locks;   // of +0x37, OPEN
};

class Match {
 public:
  virtual bool Says(Reason why, uint32_t of = kPlayers, bool with = false) = 0;

  // The run, the man and his side.
  virtual int TheRun() const = 0;
  virtual uint32_t Man() const = 0;
  virtual bool IsOpenPlay() const = 0;
  virtual bool HisSideHasTheBall() const = 0;
  virtual float Forward() const = 0;                // +1 or -1 along the pitch: the way his side attacks
  virtual float TeamHeading() const = 0;            // the bearing of that way
  virtual bool HasTheCoachsWord() const = 0;        // the coach's word for the man (+0xB748), not his role in the formation
  virtual int CoachsWord() const = 0;
  virtual Order HisOrder() const = 0;
  virtual int Doing() const = 0;                    // the order he carries out
  virtual int ThinkState() const = 0;               // of his think (+0xC0), OPEN
  virtual bool BodySaysGoOn() const = 0;            // bit 21 of his motion's flags, INF
  virtual int RunAge() const = 0;                   // frames since this run's order began

  // Men and the ball.
  virtual uint32_t ManOnTheBall() = 0;              // nobody: 255
  virtual uint32_t PassedTo() const = 0;
  virtual uint32_t SidesManOnTheBall() = 0;         // of a set piece, the holder, the man passed to
  virtual uint32_t Keeper() = 0;                    // of his side
  virtual bool KeeperHoldsIt(uint32_t keeper) = 0;
  virtual bool IsOnThePitch(uint32_t player) const = 0;
  virtual bool IsAnOutfielder(uint32_t player) const = 0;
  virtual Kick KickOf(uint32_t player) const = 0;
  virtual bool IsAKick(int motion) const = 0;
  virtual uint32_t PassTargetOf(uint32_t player) const = 0;    // +0x1490, INF
  virtual int AskedMotion(uint32_t player) const = 0;
  virtual uint32_t AskedTarget(uint32_t player) const = 0;
  virtual int ThinkTick() const = 0;                // his +0x14A8, OPEN
  virtual Touch LastTouch() const = 0;
  virtual uint32_t TouchBy() = 0;                   // the man who touched it
  virtual uint32_t TouchFor() = 0;                  // the man it was meant for
  virtual int Now() const = 0;

  virtual Vec3 Position(uint32_t player) const = 0;
  virtual float Facing(uint32_t player) const = 0;
  virtual Vec3 ThinkPlace() const = 0;              // where his formation wants him
  virtual Vec3 Ball() const = 0;

  // The pitch and its lines.
  virtual float GoalAreaLine() const = 0;
  virtual float HalfLength() const = 0;
  virtual float HalfWidth() const = 0;
  virtual float LineOfHisSide() = 0;                      // what IsBeyondTheLine measures from
  virtual bool IsBeyondTheLine(float margin) = 0;         // the offside line, or a loose ball or its receiver if farther
  virtual bool IsBeyondOffsideLine(float margin) = 0;

  // PES's clock.
  virtual int Fps() = 0;
  virtual float FpsAsFloat() = 0;

  // Sums PES does in functions of its own.
  virtual float Bearing(const Vec3& from, const Vec3& to) = 0;            // may answer 360
  virtual float BearingInTurn(const Vec3& from, const Vec3& to) = 0;      // below 360
  virtual float Atan2(float along_x, float along_z) = 0;
  virtual float KickBearing(uint32_t player) = 0;                         // from where he is to where his motion takes him
  virtual float BearingBetween(uint32_t from, uint32_t to) const = 0;     // from PES's table
  virtual float DistanceSquaredBetween(uint32_t a, uint32_t b) const = 0;  // from PES's table
  virtual float FramesUntilAtBall(uint32_t player) const = 0;

  // His place, as the runs work it out, and the ways to it.
  virtual void FindPlace() = 0;
  virtual Vec3 Place() const = 0;                         // as last found
  virtual float FramesToCutOut(uint32_t opponent, float ball_mps) = 0;    // below 0: he cannot cut a ball to the place
  virtual bool OpponentInCone(uint32_t of, float bearing, float cone_deg, float reach_m, bool held) = 0;
};

// Whether his run is over (ends it) or goes on.
bool Stops(Match& match);

// reasons.cpp: the last list.
bool AnyLastReason(Match& match, bool held, bool cut_off);

}  // namespace pes::run_stop
