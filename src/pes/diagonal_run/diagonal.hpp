// The diagonal run, PES's run through the defence away from the man on the ball. No address of PES's here: the match is asked through Match
// (pes_adapter.cpp).
#pragma once
#include <cstdint>

#include "../vectors.hpp"
#include "numbers.hpp"

namespace pes::diagonal_run {

inline constexpr uint32_t kPlayers = 22, kTeamSize = 11;  // a man's number from 22 on: nobody
inline constexpr int kDiagonalOrder = 0x21, kOtherOrder = 0x2F;  // OPEN what 0x2F is

// A list of men by a value, as 0x140A79640 puts it in order: PES's own layout.
struct Entry {
  uint32_t player;
  float value;
};
struct Ranking {
  Entry men[2][kTeamSize];
  uint8_t count[2], rank[kPlayers];
};
static_assert(sizeof(Ranking) == 0xC8);

enum class Kind : uint8_t { kAnybody = 0, kBehindTheMarker = 2, kToAPoint = 3 };
// What the mask leaves in the run: who, which kind, and the place of a run to a point.
struct Chosen {
  uint32_t men;
  Kind kind;
};

// PES's settings 0xBD of the run, as they lie (OPEN what each is called).
struct Settings {
  uint8_t unknown_00[0x14];
  float across_of_him;        // +0x14: metres
  uint8_t unknown_18[0x0C];
  float ahead_most;           // +0x24
  float ahead_most_told;      // +0x28
  uint8_t unknown_2c[4];
  float line_least;           // +0x30: from the other side's line, not nearer
  float angle_most;           // +0x34
  uint8_t unknown_38[8];
  float angle_most_urged;     // +0x40
  float ring_most;            // +0x44
  float ring_most_urged;      // +0x48: cap of the ring's width
  float ring_least;           // +0x4C: metres
  float turn;                 // +0x50: degrees
  float least_speed;          // +0x54: km/h of the man on the ball
};
static_assert(sizeof(Settings) == 0x58);

// What is asked of the match for the side the manager works for.
class Match {
 public:
  virtual int Side() const = 0;
  virtual bool MustRunRegardless() = 0;               // the team block's +0xB6E0 (OPEN)
  virtual float AngleBetween(float a, float b) = 0;   // 0x14043A020, unsigned degrees
  virtual const Settings& RunSettings() = 0;          // 0x141E5D4C0 of 0xBD
  virtual uint32_t TeamsOwnMan() = 0;                 // our team block +0x4B40 (OPEN)
  virtual int Job(uint32_t number) = 0;               // our team block +0xB748 + number * 4 (OPEN); 0x30 may
  virtual bool HasStyle(uint32_t player, int style) = 0;
  virtual bool MayAnyway(uint32_t player) = 0;        // 0x1406171C0 (OPEN)
  virtual float UpOfTheirLine() = 0;                  // the analysis' line of the other side, up our attack
  virtual bool StylesAllowRuns() = 0;                 // the styles object +0x5D8 (OPEN)
  virtual bool IsToldTo(uint32_t player, int order) = 0;  // 0x1405C0F00
  virtual float BallCourse() = 0;                     // the bearing the ball goes
  virtual float BearingOffThePasser() = 0;            // 0x140439F90 for the manager's man on the ball (OPEN)
  virtual Vec3 BallPlaceIn(float seconds) = 0;        // PES's prediction
  virtual float AngleFromPlace(float course, float turn, uint32_t player) = 0;  // 0x140A8F7C0 then 0x140439E50
  virtual bool IsShutOut(uint32_t player) = 0;        // 0x140617480 (OPEN)
  virtual bool HasTheLine(uint32_t player) = 0;       // 0x140612FC0 (OPEN)
  virtual Vec3 PlaceHeRunsTo(uint32_t player, float side) = 0;  // 0x140695D60
  virtual uint32_t ManByTheAnalysis() = 0;            // its man on the ball
  virtual uint32_t MateInHisList(uint32_t player, int nth) = 0;  // our men by the analysis' list of him
  virtual bool MayTakePart(uint32_t player, int a, int b) = 0;   // 0x1405A4830
  virtual bool ByItsMotion(uint32_t player) = 0;      // 0x140A6E6B0 above 1 (OPEN)
  virtual float BearingOffTheMan(uint32_t on_ball) = 0;  // 0x140439F90
  virtual float BearingTable(uint32_t on_ball) = 0;   // 0x140A71260's entry for him (OPEN)
  virtual void AdjustSide(uint32_t player, float& side) = 0;  // 0x140695310 then 0x140695550
  virtual bool IsTakenAlready(uint32_t player, const Vec3& place) = 0;  // 0x1405A3080 (OPEN)
  virtual bool BallInConeTo(uint32_t player, float cone, float reach) = 0;  // 0x140A53DA0 at the ball
  virtual bool PasserHasRoom(float cone, float reach) = 0;  // 0x140A4E720 of the man on the ball
  virtual bool IsWorthTheEnd(uint32_t player) = 0;    // 0x140612D70 (OPEN)
  virtual Vec3 VelocityToo(uint32_t player) = 0;      // 0x140A6C780, metres a tick
  virtual float BearingOf(const Vec3& going) = 0;     // 0x14046F230
  virtual float BallUpIn(float seconds) = 0;          // PES's prediction, towards the goal we attack
  virtual float UpOfTheLine() = 0;                    // the analysis' line of our side (OPEN), +(side+3)*20, up our attack
  virtual float ToKmh(float a_tick) = 0;              // 0x14042D470
  virtual float BodyBearing(uint32_t player) = 0;     // 0x1404AB8E0
  virtual bool IsKicking(uint32_t player) = 0;        // 0x140A6E340 of his motion
  virtual bool RunIsSwitchedOn() = 0;                 // 0x140CA1A50, yes in the finished game
  virtual bool InPlay() = 0;
  virtual bool WeHaveTheBall() = 0;
  virtual uint32_t Carrier() = 0;                     // PES's own, may be nobody
  virtual bool IsOnThePitch(uint32_t player) = 0;
  virtual bool IsUrgedOn() = 0;                       // grade 0 of our man on the ball (OPEN), 0x140A50250
  virtual uint32_t TeamsManForTheBall() = 0;          // the team block's +0x78 (OPEN)
  virtual int RoleOf(uint32_t number) = 0;
  virtual bool PassesTheRoleGate(uint32_t player) = 0;  // 0x1406405C0 over the team's +0xC48 (OPEN)
  virtual float Across(uint32_t player) = 0;
  virtual float BallAcross() = 0;
  virtual float PitchGoalAreaHalfWidth() = 0;
  virtual float PitchHalfWidth() = 0;                 // the pitch's +0x4
  virtual bool BallInHisCone(uint32_t player, float cone, float reach) = 0;  // 0x140A53DA0 up our attack
  virtual int Motion(uint32_t player) = 0;
  virtual float Facing(uint32_t player) = 0;
  virtual float AttackHeading() = 0;
  virtual float Turn(float from, float to) = 0;       // signed degrees
  virtual bool IsTheReference(uint32_t player) = 0;   // the manager's man on the ball
  virtual uint32_t Reference() = 0;
  virtual float FpsAsFloat() = 0;
  virtual int RunAge(uint32_t number) = 0;
  virtual bool IsDown(uint32_t player) = 0;           // 0x140A53460 (OPEN)
  virtual bool IsTakenUp(uint32_t player) = 0;        // 0x14050F560 of his record (OPEN)
  virtual int NoteOfHisRun(uint32_t number) = 0;      // the team block's +0x288 + number * 64; 2: behind the marker
  virtual float GoingAcross(uint32_t player) = 0;     // where 0x140A76240 puts him, across
  virtual float Bearing(uint32_t from, uint32_t to) = 0;  // 0x140439FE0
  virtual bool IsBeyondTheBall(uint32_t player, float margin) = 0;  // 0x140A4C720
  virtual float PitchOuterLine() = 0;                 // the pitch's +0x20
  virtual float SprintPerTick(float kmh) = 0;         // 0x14043C430
  virtual float SpeedInAll(uint32_t player) = 0;      // metres a tick, up and down too
  virtual bool EndsAnyway(uint32_t player) = 0;       // 0x140696E70

  virtual uint32_t LeftOutOfPoints() = 0;             // 0x140A63020 (OPEN)
  virtual void AskBeforePoints() = 0;                 // 0x140599D90, its answer unused (OPEN)
  virtual uint32_t InOrderOfRank(int nth) = 0;        // the analysis' men of our side
  virtual float MeasureOf(uint32_t player) = 0;       // the analysis' value of a man there
  virtual int Order(uint32_t number) = 0;             // in the block the search is asked with
  virtual bool IsFree(uint32_t number_order, uint32_t player) = 0;  // the priority gate for a diagonal
  virtual bool MotionFlag(uint32_t player, int bit) = 0;  // of his motion's flags at +8
  virtual uint32_t SinceLast(uint32_t player, int order) = 0;  // ticks
  virtual bool IsBusy(uint32_t player) = 0;           // 0x1405A7FE0 (OPEN)
  virtual bool PointFor(uint32_t player, Vec3& point) = 0;  // 0x1406966A0
  virtual int OrderGroup(int order) = 0;              // 0x140A40050
  virtual bool HoldsBack(uint32_t number) = 0;        // our team block +0x8C1F + number (OPEN)
  virtual int PositionClass(uint32_t player) = 0;     // 0x140A580A0 of his record
  virtual bool MayStillTakePart(uint32_t player) = 0;
  virtual bool IsNamed(uint32_t number) = 0;          // the analysis' flag word (OPEN), +0x24D38/+0x24D44
  virtual bool MayRunBehind(uint32_t player) = 0;     // 0x140593BD0 (OPEN)
  virtual int Tracked(uint32_t player) = 0;           // 0x140A58320 of his record (OPEN)
  virtual float Speed(uint32_t player) = 0;           // along the ground, metres a tick
  virtual float PerTick(float kmh) = 0;
  virtual uint32_t MarkerOf(uint32_t player) = 0;
  virtual bool HasTimeOnTheBall(uint32_t player) = 0; // OPEN, 0x140A4C9A0
  virtual void PlaceToAimAt(uint32_t player, Vec3& place) = 0;  // 0x140596C30 (OPEN)
  virtual float FarnessOfPlace(uint32_t player, const Vec3& place) = 0;  // 0x14059A1F0 (OPEN)
  virtual Vec3 Place(uint32_t player) = 0;
  virtual Vec3 BallPlace() = 0;
  virtual float ArcTangent(float x, float z) = 0;     // radians
  virtual bool OpponentInCone(uint32_t of, float bearing, float cone, float reach) = 0;  // 0x140A4E720
  virtual bool PassLooksOn(uint32_t player) = 0;      // 0x140615AC0
  virtual void Sort(Ranking& list) = 0;               // 0x140A79640
  virtual int StrongFoot(uint32_t player) = 0;        // 0 right, 1 left
  virtual float SpeedSquared(uint32_t player) = 0;    // along the ground
  virtual float Course(uint32_t player) = 0;          // the bearing he runs
  virtual float PerTickToo(float kmh) = 0;            // 0x1404C8DC0
  virtual Vec3 GoingTo(uint32_t player) = 0;          // 0x140A76240 of his body
  virtual bool IsUnderWay(uint32_t player) = 0;       // 0x140A6E6B0 above 1 (OPEN)
  virtual float LeftToGo(uint32_t player) = 0;        // 0x140A760E0 from where he stands (OPEN)
  virtual float BearingFrom(const Vec3& from, const Vec3& to) = 0;  // 0x140439EF0
  virtual bool OpponentInConeClose(uint32_t of, float bearing, float cone, float reach) = 0;  // 0x140A4E720, its other flag
  virtual bool BallIsBeyond(uint32_t player, float margin) = 0;  // 0x140A4C720, the ball against the man
  virtual float Forward() = 0;                        // 1 or -1: the goal we attack
  virtual uint32_t ManARunToAPointIsOff() = 0;        // 0x140A63020 (OPEN)
  virtual float CrowdValue(uint32_t player) = 0;      // the analysis' measure at +0x2470C (OPEN)
  virtual float Up(uint32_t player) = 0;
  virtual float BallUp() = 0;
  virtual float PitchBoxLine() = 0;
  virtual bool ManInCone(uint32_t of, uint32_t at, float cone, float reach) = 0;  // 0x140A53DA0 up our attack
  virtual bool HasManInHisCone(uint32_t of, float cone, float reach) = 0;         // 0x140A4E720 up our attack
  virtual bool IsLevelWith(uint32_t player, float margin) = 0;  // 0x140A4C9A0 with a margin
  virtual float DistanceSquared(uint32_t a, uint32_t b) = 0;
  virtual bool AskBeforeSheet(uint32_t player, int what) = 0;  // 0x140A63950 (OPEN)
  virtual float SheetAcross(uint32_t number) = 0;     // the team block's +0x48FC + number * 12 (OPEN)
};

// The man the run is made off: PES's man on the ball, or, when PES names none and he is graded on, the team's.
uint32_t ManOnTheBall(Match& m);
// The ball is not in front of him, up our attack, unless he is an outlet by role (3, 4, 6, 9) anyway.
bool HasNoBallInFront(Match& m, uint32_t player, const Numbers& n);
// The man on the ball is out towards a line with time and pace to play it along the run, looking that way.
bool HasTheLane(Match& m, const Numbers& n);
// His run takes him somewhere else already: sprinting up the pitch, back past the man on the ball, or to a spot with an opponent in the way.
bool IsSetElsewhere(Match& m, uint32_t player, const Numbers& n);
// Which side he runs to, 1 or -1 (the two last steps, 0x140695310 and 0x140695550, may change it).
float RunSide(Match& m, uint32_t player, const Settings& s, const Numbers& n);
// Level with the ball beside it: not ahead of him by what is asked, not sprinting up the pitch, not out wider than the ball in the wings.
bool IsLevelBesideTheBall(Match& m, uint32_t player, const Numbers& n);
// The worth of a man's run: his distance short of the other side's line, or 0. `how` is what the run keeps about him.
float Worth(Match& m, uint32_t player, uint8_t& how, const Numbers& n);
// The run is over: too far from the ball, off his place, past the lines, turned away from, or no longer running at it.
bool MustEnd(Match& m, uint32_t player, const Numbers& n);
bool Stops(Match& m, uint32_t player, const Numbers& n);

// The man may break away off the man on the ball: we are graded on, and he is on the middle's side of him.
bool IsFitToBreakAway(Match& m, uint32_t player, const Numbers& n);
// The man stands where a run to a point starts from: beside the man it is run off, that one marking nothing of the way.
bool IsAtAPoint(Match& m, uint32_t player, const Numbers& n);
// The first man of the side, in order, who can run to a point of his own: marks him, and says where.
bool RunToAPoint(Match& m, uint32_t& men, Vec3& point, const Numbers& n);
// The first, by the list with the men inside the ball put ahead, who can run behind his marker: marks him.
bool RunBehindTheMarker(Match& m, uint32_t& men, const Numbers& n);
// Who may, and of which kind; `point` is written only for a run to a point.
Chosen WhoMay(Match& m, Vec3& point, const Numbers& n);

}  // namespace pes::diagonal_run
