// The last list of the run stop rule (run_stop): each answers yes when this man's run is over, no to go on to the next rule.
// No address of PES's here: the match is asked through Match (pes_adapter.cpp).
#pragma once
#include <cmath>
#include <cstdint>

#include "../angles.hpp"
#include "../ball_flight/pes_memory.hpp"
#include "../vectors.hpp"

namespace pes::stop_list {

using ball_flight::Vec3;

inline constexpr uint32_t kPlayers = 22, kTeamSize = 11;  // a man's number from 22 on: nobody

// The pitch, from the middle, metres.
struct Pitch {
  float half_length, goal_half_width, goal_area_line, goal_area_half_width, box_line, box_half_width, penalty_mark;
};

// Somebody as PES's lists by distance have him.
struct Near {
  uint32_t player;
  float distance2;
};

class Match {
 public:
  virtual uint32_t Man() const = 0;
  int Side() const { return Man() >= kTeamSize && Man() < kPlayers; }
  uint32_t Number() const { return Man() < kPlayers ? Man() % kTeamSize : 0; }

  virtual float Forward() = 0;                    // +1 or -1 along the pitch: the way his side attacks
  virtual float Heading() = 0;                    // the bearing of that way
  virtual Pitch ThePitch() const = 0;
  virtual Vec3 Ball() const = 0;
  virtual Vec3 BallNow() = 0;                     // the ball object's own
  virtual Vec3 Position(uint32_t player) = 0;
  virtual float Facing(uint32_t player) = 0;
  virtual Vec3 Aim(uint32_t player) = 0;          // where his motion takes him
  virtual Vec3 NextPoint(uint32_t player) = 0;    // the point of his way he makes for
  virtual float Course(uint32_t player) = 0;      // where he runs, or looks if he is slower than 0.69 m a second
  virtual Vec3 Velocity(uint32_t player) = 0;     // metres a tick, INF
  virtual Vec3 Ahead(uint32_t player, int ticks, float speed) = 0;  // where his motion has him then

  virtual uint32_t ManOnTheBall() = 0;
  virtual uint32_t SidesManOnTheBall(int side) = 0;
  virtual int TouchKind() = 0;                    // of the ball's last event
  virtual bool IsOnThePitch(uint32_t player) = 0;
  virtual bool CanTakePart(uint32_t player) = 0;
  virtual uint32_t NearestOpponent() = 0;         // PES's own answer for the man, may be nobody
  virtual Near NearestOfOtherSide() = 0;          // by the man's list
  virtual float DistanceSquared(uint32_t a, uint32_t b) = 0;
  virtual float BearingBetween(uint32_t from, uint32_t to) = 0;

  virtual int State(uint32_t number) = 0;         // the order each man of his side carries out, by number
  virtual int OrderKind(uint32_t number) = 0;
  virtual int ThinkState(uint32_t player) = 0;
  virtual int ThinkGoing(uint32_t player) = 0;    // OPEN, 0x140A58320
  virtual int RunAge() = 0;                       // ticks since his order began
  virtual int Fps() = 0;
  virtual float FpsAsFloat() = 0;
  virtual int DoingNow(uint32_t player) = 0;      // the motion of his body
  virtual bool IsAKick(int motion) = 0;

  virtual uint32_t AreaBits(float x, float z) = 0;            // bit 12: PES's area for a cross, INF
  virtual bool IsInTheFirstArea(const Vec3& at) = 0;         // 0x140A4F1E0 answers 0
  virtual bool BallAtTheByline() = 0;
  virtual bool IsBeyondOffsideLine(float margin) = 0;
  virtual bool IsBeyondTheLine(float margin) = 0;
  virtual float Bearing(const Vec3& from, const Vec3& to) = 0;
  virtual float Atan2(float along_x, float along_z) = 0;
  virtual bool OpponentInCone(uint32_t of, float bearing, float cone_deg, float reach_m) = 0;
  virtual float GoalBearing() = 0;                             // of the way his side attacks, from the engine's own table
  virtual void FindPlace() = 0;
  virtual Vec3 Place() const = 0;
  virtual int OpponentsNearThePlace(float radius_m) = 0;
  // A cone from a point on the ground, the ball's place (`point` 22) or where a man stands: `bearing`, `cone_deg` wide, `reach_m` long, and from
  // `inner_m` (PES's third distance, INF).
  virtual int OpponentsInConeFrom(uint32_t point, float bearing, float cone_deg, float reach_m, float inner_m) = 0;  // how many of them (0x140A4FEA0)
  virtual bool IsInConeFrom(uint32_t player, uint32_t point, float bearing, float cone_deg, float reach_m, float inner_m) = 0;  // 0x140A53DA0
  virtual bool IsMarkedMan() = 0;                              // 0x140695110, OPEN
  virtual float PerTick(float km_h) = 0;                       // 0x1404C8DC0, INF: km/h into metres a tick

  virtual float Distance(uint32_t a, uint32_t b) = 0;          // metres, from PES's table
  virtual float DistanceSquaredToBall(uint32_t player) = 0;
  virtual Vec3 FormationPlace(uint32_t number) = 0;            // +0x4B4C of the team, INF
  virtual Vec3 PlannedPlace(uint32_t number) = 0;              // +0x46E4 of the team, INF
  virtual int OpponentsNearHim(float radius_m) = 0;            // 0x140A4E250
  virtual uint32_t OpponentByDistance(uint32_t rank) = 0;      // the other side's `rank`th nearest to the man
  virtual uint32_t MateByForwardness(uint32_t rank) = 0;       // his side's `rank`th man in PES's ranking the way it attacks
  virtual uint32_t OpponentByForwardness(uint32_t rank) = 0;   // the other side's, in the same ranking
  virtual Vec3 MovePerTick(uint32_t player) = 0;               // +0x574 of his motion
  virtual float FramesUntilAtBall(uint32_t player) = 0;
  virtual bool IsBeyondOffsideLineFor(uint32_t player, float margin) = 0;
  virtual bool AnotherHasTheCounter() = 0;                     // 0x14068CB80, INF

  virtual Vec3 TargetPoint(uint32_t player) = 0;               // 0x140A75720, of his motion, INF
  virtual float PerTickOf(float km_h) = 0;                     // 0x14043C430, INF: km/h into metres a tick
  virtual int SideState() = 0;                                 // 0x140A62180 of his side, OPEN
  virtual bool SideHasTactic(int tactic) = 0;                  // 0x140A63950, INF
  virtual int CoachsWordFor(uint32_t number) = 0;              // +0xB748 of the team: the coach's word for the man
  virtual bool ChecksSecondLine() = 0;                         // 0x140A64030 asked about check 9, OPEN
  virtual int SideCount() = 0;                                 // 0x140A50250 of his side and 2, OPEN
  virtual bool MayBeSentForTheCross() = 0;                     // 0x1405A5FF0, INF
  virtual float LineOf(int side) = 0;                          // +0x68 of the analysis, whole metres along: INF a line of that side
  virtual bool AnotherInCone(uint32_t of, float bearing, float cone_deg, float reach_m) = 0;  // 0x140A4EAF0, OPEN who it counts
  virtual float TeamFramesUntilAtBall(uint32_t player) = 0;    // by the team's own table (+0xC060)
  virtual uint32_t SideTarget() = 0;                           // 0x140A63020 of his side, INF: the man the ball is for
  virtual Near OpponentAtRank(uint32_t rank) = 0;              // by the man's list of distances
  virtual bool IsOpponentOutfield(uint32_t rank) = 0;          // his position (+0x4C00 of the other team) is not the goalkeeper's
  virtual bool IsPointInCone(uint32_t player, const Vec3& point, float bearing, float cone_deg, float reach_m) = 0;  // 0x140A53DA0
  virtual float OffsideLine(int side) = 0;                     // x of that side's line
  virtual bool CanStillGetIt() = 0;                            // 0x140594A10 for the man, INF
  virtual uint32_t EventsMan() = 0;                            // 0x140A62E40 of what 0x140A3E900 names, OPEN
  virtual uint32_t FramesLeftOfPass(uint32_t passer) = 0;      // 0x140653480, INF
  virtual uint32_t FramesToPlace() = 0;                        // 0x140655660: the man to the place last found, INF
  virtual float BearingOfLineWith(uint32_t player) = 0;        // 0x140A71260 of the analysis, OPEN
  virtual int PositionOf(uint32_t number) = 0;                 // +0x4C00 of the team: 0 the goalkeeper
  virtual Vec3 AdjustedPlace() = 0;                            // 0x140599FF0 of the place last found, OPEN
  virtual bool IsInTheBallsArcs(float bearing) = 0;            // 0x140A72180 of the analysis +0x24C6A, INF
  virtual Vec3 Stepped(const Vec3& from, float heading, float length_m) = 0;
  virtual bool CrossSideAllows(uint8_t flag) = 0;              // 0x140694EE0, OPEN
  virtual int PathPoints(uint32_t player) = 0;                 // of his motion
  virtual Vec3 PathPoint(uint32_t player, uint8_t index) = 0;
  virtual bool CrossesLineAcross(const Vec3& a, const Vec3& b, float x, Vec3& out) = 0;  // the way a-b over the line across the pitch at x
  virtual float TeamSoonest(uint32_t player) = 0;              // frames until he is at the ball, by the team's own table
  virtual int EventTick() = 0;                                 // of the ball's last event
  virtual int Tick() = 0;
  virtual uint32_t EventPlayer() = 0;                          // the man of the ball's last event
  virtual bool IsEngaged(uint32_t player) = 0;                 // 0x1408C75C0 says 2 or 1 of him, OPEN
  virtual bool OpponentInConeUnflagged(uint32_t of, float bearing, float cone_deg, float reach_m) = 0;  // 0x140A4E720, both flags off
  // The way of `length_m` on `heading` kept on the pitch (0x140A544D0, 2.5 m), and whether opponent `of` can cut a ball of `speed_mps` to the man
  // along it: frames, below 0 where he cannot (0x14069CD40).
  virtual void AimAhead(float heading, float length_m) = 0;
  virtual float FramesToCutBall(uint32_t opponent, float speed_mps) = 0;

  // The cross: who else goes for it.
  virtual bool MayGoForACross() = 0;                           // 0x1405A8290
  virtual bool IsNamedForTheCross() = 0;                       // 0x1406940F0, INF
  virtual bool SideIsCrossing() = 0;                           // 0x140643A30
  virtual bool CrossIsOpenToHim() = 0;                         // 0x140642810
  virtual uint8_t MenWantedForTheCross() = 0;                  // 0x140642D00
  virtual int CrossRank(uint32_t player) = 0;                  // PES's ranking of the side's men
  virtual bool WaitsOn(uint32_t player, uint32_t* whom) = 0;   // 0x1406431E0: true: held for something else; else whom he waits on
};

// The bearing from `from` to `to` over the ground as these rules work it out: 0 where they meet, else from 0 to 360.
inline float WayTo(Match& match, const Vec3& from, const Vec3& to) {
  if (to.z == from.z && to.x == from.x) return 0.0f;
  float way = match.Atan2(to.x - from.x, to.z - from.z);
  if (0.0f > way) way += kFullTurn_rad;
  return way * kDegreesPerRadian;
}

// Squared, on the ground, z first as PES sums it.
inline float Apart2(const Vec3& a, const Vec3& b) {
  const float x = a.x - b.x, z = a.z - b.z;
  return z * z + x * x;
}

// Whether `b` is more than `margin` farther than `a` the way his side attacks (0x140A4C720).
inline bool IsFarther(float forward, float a, float b, float margin) { return forward * b > (forward * margin + a) * forward; }

// -1 below 0, else 1: how these rules tell the sides of the pitch and of the ball apart.
inline float SignOf(float side) { return 0.0f > side ? -1.0f : 1.0f; }

// PES's frames of `seconds`: what a run's age is compared with.
inline uint32_t Frames(Match& match, float seconds) { return uint32_t(int64_t(match.FpsAsFloat() * seconds + 0.5f)); }

// A pass or a shot, of the ball's events.
inline bool IsStrike(int kind) { return (kind >= 1 && kind <= 3) || kind == 16; }

// The length of a vector, summed as PES sums it.
inline float Length(const Vec3& v) { return std::sqrt(v.y * v.y + v.x * v.x + v.z * v.z); }
// The same over the ground only, for the rules where PES leaves the height out.
inline float GroundLength(const Vec3& v) { return std::sqrt(v.z * v.z + v.x * v.x); }

// out_wide.cpp
bool NextToTheBallOutWide(Match& match);
bool BallLevelWithHim(Match& match);
bool AnotherIsTheNearerChoice(Match& match);
bool TeamMateCrowdsHim(Match& match);
bool PassGoesAcrossAway(Match& match);
// towards_goal.cpp
bool ManOnTheBallLooksElsewhere(Match& match);
bool OpponentRunsWithHim(Match& match);
bool StraightBeyondTheBall(Match& match);
bool InTheWayToGoal(Match& match);
// cross.cpp
bool CrossNeedsMen(Match& match);

// shut.cpp
bool WayFromTheBallIsShut(Match& match);
bool StandingInCover(Match& match);
bool CoveredAheadOfTheBall(Match& match);
bool WaitedBehindAShutWay(Match& match, bool cut_off);
// wide.cpp
bool WideOfABallInTheMiddle(Match& match);
bool WrongSideForTheCross(Match& match);
bool PlaceWiderThanTheBall(Match& match);
// ahead.cpp
bool OpenForTheSquarePass(Match& match);
bool OutWideWhenTheBallIsReached(Match& match);
bool AnotherCounterRunnerHasIt(Match& match);

// spent.cpp
bool DribblerSprintsAway(Match& match, bool cut_off);
bool WaitedTooLongShutOff(Match& match, bool cut_off);
bool TooFarFromTheBall(Match& match);
bool RunningWideOfTheBox(Match& match);
bool TikiTakaCallsHimBack(Match& match);
bool SecondLineRunSpent(Match& match);
bool SecondLineRunPastTheLine(Match& match);
// for_a_cross.cpp
bool NoCrossCanReachHim(Match& match);
bool NotNeededForTheCross(Match& match);
bool NoCrossComing(Match& match, bool held);

// another.cpp
bool AnotherChanceRunnerHasIt(Match& match);
bool AnotherServesAsWell(Match& match);
bool AnotherChanceRunHoldsIt(Match& match);
bool AnotherChanceRunNearer(Match& match);
bool AnotherHasJustPlayedIt(Match& match);
// too_late.cpp
bool ChanceRunTooLate(Match& match);
bool ThereBeforeThePass(Match& match);
bool BackPostRunOver(Match& match);
// end.cpp
bool PlaceOffTheCross(Match& match, const Vec3& place, uint8_t flag);
bool NoAngleToBeFound(Match& match);
bool CoveredOutWide(Match& match);
bool TeamMateStandsBetween(Match& match);
bool InTheBallsChannel(Match& match);
bool PlaceAcrossTheGoal(Match& match);
bool OverlapTakesTheRoom(Match& match);
bool TooFarBeyondTheBall(Match& match);

}  // namespace pes::stop_list
