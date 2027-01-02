// The questions, free of PES's memory. Man = 0..21; a number above 21 is nobody.
#pragma once
#include <cstdint>

#include "../touch_memory.hpp"

namespace pes::stop_first {

using Vec3 = pes::touch::Vec3;
inline constexpr uint32_t kPlayers = pes::touch::kPlayers, kTeamSize = pes::touch::kTeamSize;
inline constexpr int kNoWord = 0x30;  // the coach says nothing to a man

class Match {
 public:
  virtual uint32_t Man() const = 0;
  virtual uint32_t ManOnTheBall() = 0;
  virtual uint32_t PassedTo() = 0;
  virtual Vec3 Ball() = 0;
  virtual Vec3 Position(uint32_t player) = 0;
  virtual float Facing(uint32_t player) = 0;
  virtual float BearingFromBall(uint32_t to) = 0;  // of that man
  virtual float Turn(float from, float to) = 0;
  virtual float BearingBetween(uint32_t from, uint32_t to) = 0;
  virtual float DistanceSquared(uint32_t a, uint32_t b) = 0;
  virtual uint32_t Nearest(int side, int at) = 0;  // the side's men, nearest the ball first
  virtual int Action(uint32_t player) = 0;         // the motion he is in
  virtual float KickHeading(uint32_t player) = 0;
  struct Asked {
    int motion;
    uint32_t target;
  };
  struct Passing {
    uint32_t target;
    int after;  // OPEN: +0x1494 of his info, 0 while the pass target holds
  };
  virtual Passing PassOf(uint32_t player, Asked* asked) = 0;

  // Another runs that depth
  virtual int CoachsWord(int number) = 0;       // for the man at this number of the side
  virtual int CoachsZone() = 0;                 // OPEN: team +0xB824
  virtual int ZoneOfHisPlace() = 0;             // of where he stands
  virtual int ZoneOfHisAim() = 0;               // of where his motion takes him
  virtual Vec3 PlannedPlace(uint32_t player) = 0;  // the place 0x140596C30 gives him
  virtual bool StaysInsideTheBall() = 0;        // team +0xB6F6
  virtual int IndexInSide() = 0;                // 0x1404587B0
  virtual bool CanTakePart(uint32_t player) = 0;
  virtual bool IsBeyond(float margin) = 0;      // 0x140A4C9A0
  virtual float Course(uint32_t player) = 0;   // degrees, the way he moves
  virtual Vec3 Velocity(uint32_t player) = 0;  // metres a tick
  virtual float PerTick(float kmh) = 0;        // INF: 0x1404C8DC0
  virtual float FramesPerSecond() = 0;

  // The last touch
  virtual int LastTouchKind() = 0;            // pes::touch::Event::Kind
  virtual int TicksSinceLastTouch() = 0;
  virtual int TicksHisRunHasLasted() = 0;     // INF: of his run's record, +8 less +4
  virtual Vec3 LastTouchGoesTo() = 0;         // INF: 0x140A6CBD0 of the event
  virtual int WholeFramesPerSecond() = 0;
  virtual float Forward() = 0;                // +1 or -1 along x

  // At the goal area line
  virtual float GoalAreaLine() = 0;  // metres from the halfway line
  virtual int OrderKind() = 0;       // of his team's order to him
  virtual bool IsPast(float of, float than, float margin) = 0;  // 0x140A4C720, the way his side attacks
  virtual float Heading() = 0;       // degrees, of his side's attack
  virtual float Atan2(float along_x, float along_z) = 0;
  virtual bool OpponentInTheCone(uint32_t of, float bearing, float cone_deg, float reach_m, bool flag) = 0;  // 0x140A4E720; OPEN: its flag
  virtual float BearingToBall(uint32_t from) = 0;
  virtual uint32_t OpponentByDepth(int at) = 0;  // INF: the other side's men in the order 0x140A71500 gives
  virtual bool OpponentInTheFan(uint32_t opponent, float bearing, float cone_deg, float reach_m) = 0;  // seen from him

  virtual bool OpponentWithin(float metres) = 0;  // INF: 0x140A4E250
  virtual float BoxLine() = 0;                    // metres from the halfway line

  // Open before goal
  virtual float GoalAreaHalfWidth() = 0;
  virtual uint32_t SidesManOnTheBall(int side) = 0;
  virtual float DistanceToBallSquared(uint32_t player) = 0;
  virtual int OtherSideOf(int side) = 0;
  virtual uint32_t NearestToHim(int side, int at) = 0;  // that side's men, nearest him first
  virtual float BearingOf(uint32_t from, uint32_t to) = 0;  // 0x140439FE0

 protected:
  ~Match() = default;
};

// 0x1405A7D10: is a pass going to him? With `or_a_look`, a man on the ball who faces him from near is enough.
bool PassGoesToHim(Match& match, bool or_a_look);
// 0x14068BD90: does another already run at the depth he would?
bool AnotherRunsThatDepth(Match& match);
// 0x14068F600
bool AtTheGoalAreaLine(Match& match);
// 0x14068A8C0, never for a man `held` to his run
bool OpenBeforeGoal(Match& match, bool held);
// 0x14068A730, `run` is the kind of run he is in
bool FreeNearTheBall(Match& match, int run);
// Nobody is on the ball, and it was passed since his run began, a second ago at most.
bool APassSinceHisRunBegan(Match& match);
// 0x140692A00
bool PassStopsShortOfHim(Match& match);
// 0x140692580
bool LongPassHeIsNotRunningOnTo(Match& match);
// 0x140692810
bool PassWentShortBehindHim(Match& match);

}  // namespace pes::stop_first
