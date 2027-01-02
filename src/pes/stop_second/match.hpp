// What the rules in this folder ask of the match. No address of PES's here: pes_adapter.cpp answers.
#pragma once
#include <cstdint>

#include <cmath>

#include "../angles.hpp"
#include "../ball_flight/pes_memory.hpp"
#include "../vectors.hpp"

namespace pes::stop_second {

using ball_flight::Vec3;

inline constexpr uint32_t kPlayers = 22, kTeamSize = 11;  // a man's number from 22 on: nobody

// Degrees between two bearings, either way (0x14043A0A0 with its sign dropped).
inline float Apart(float a, float b) { return std::abs(TurnFromTo(a, b)); }

// The bearing from one place to another as PES works it out from its arctangent, [0, 360); 0 when they are the same.
class Match;
float TurnedBearing(Match& match, const Vec3& from, const Vec3& to);

// One of the ball's events.
struct Played {
  int32_t kind;
  uint32_t tick;
  uint64_t record;
};

class Match {
 public:
  virtual uint32_t Man() const = 0;
  int Side() const { return Man() >= kTeamSize && Man() < kPlayers; }
  uint32_t Number() const { return Man() < kPlayers ? Man() % kTeamSize : 0; }

  virtual float Heading() = 0;                  // the bearing of the way his side attacks
  virtual uint8_t ForwardByte() = 0;            // +1 or -1 along the pitch, as the team has it
  virtual Vec3 Ball() = 0;
  virtual const Vec3& Position(uint32_t player) = 0;  // his own record
  virtual float Facing(uint32_t player) = 0;
  virtual float Course(uint32_t player) = 0;    // where he runs, or looks if he is slower than 0.69 m a second
  virtual float KickBearing(uint32_t player) = 0;
  virtual float BearingBetween(uint32_t from, uint32_t to) = 0;     // from the match's own table
  virtual float Atan2(float along_x, float along_z) = 0;            // radians

  virtual uint32_t ManOnTheBall() = 0;
  virtual uint32_t SidesManOnTheBall(int side) = 0;
  virtual uint32_t PassedTo() = 0;              // the analysis' man the ball goes to, INF
  virtual int ThinkState(uint32_t player) = 0;
  virtual int RunAge() = 0;                     // ticks since his order began
  virtual float FpsAsFloat() = 0;

  virtual bool IsBeyondOffsideLine(float margin) = 0;
  virtual bool IsPast(float than_x, float x, uint8_t forward, float margin) = 0;  // 0x140A4C720
  virtual bool OpponentInCone(uint32_t of, float bearing, float cone_deg, float reach_m, uint8_t flag = 1) = 0;  // flag: OPEN
  virtual float OffsideLine(int side) = 0;
  virtual float BoxLine() = 0;                  // from halfway
  virtual float BearingFromBall(const Vec3& to) = 0;
  virtual uint8_t ForwardRank(uint32_t player) = 0;  // his place among the men ordered by how far forward they are
  virtual Vec3 Place() = 0;                     // where PES puts him for the ball, 0x140596C30
  virtual float SquaredDistance(uint32_t from, uint32_t to) = 0;  // as from's list by distance has it
  virtual float BearingOfMen(uint32_t from, uint32_t to) = 0;     // from where the one stands to the other
  virtual Vec3 AdjustedPlace() = 0;             // finds his place, then PES's adjustment of it

  // Asked by the cross rule, which is told a side and no man.
  virtual uint8_t ForwardByteOf(int side) = 0;
  virtual uint32_t ManForTheBall(int side) = 0;
  virtual uint32_t AttackState(int side) = 0;                  // team +0xA50C, OPEN
  virtual uint32_t LastEventsPlayer() = 0;
  virtual Played EventAgo(int back) = 0;
  virtual const Vec3& PlaceOf(const Played& played) = 0;       // where the ball was
  virtual uint32_t Tick() = 0;
  virtual int Fps() = 0;
  virtual int MotionAction(uint32_t player) = 0;
  virtual uint32_t ManNamedBy(uint32_t player) = 0;            // his record +0x1C, INF the man he kicks to
  virtual int PlaceAnswer(int side, const Vec3& at, uint32_t state) = 0;  // 0x140A510F0
  virtual const Vec3& BallRecord() = 0;                        // the analysis' ball
  virtual const Vec3& BallNow() = 0;                           // the ball object's own
  virtual float GoalBearing(uint8_t forward) = 0;
  virtual float BearingInTurn(const Vec3& from, const Vec3& to) = 0;

  virtual int ThinkGoing(uint32_t player) = 0;                  // 0x140A58320, OPEN
  virtual float BearingOfAim(uint32_t player) = 0;              // from him to where his motion takes him
  virtual void StepAhead(uint32_t player, float heading, float length_m) = 0;  // the end of the line PathMeets is given
  virtual float Speed(uint32_t player) = 0;                     // metres a tick
  virtual float PerTick(float km_h) = 0;                        // 0x1404C8DC0
  virtual float PerTickOf(float km_h) = 0;                      // 0x14043C430
  virtual uint8_t PathPoints(uint32_t player) = 0;
  virtual uint8_t PathIndex(uint32_t player) = 0;               // the point he makes for, INF
  virtual const Vec3& PathPoint(uint32_t player, uint8_t index) = 0;
  // Whether the leg a-b crosses the line from `from` to StepAhead's end, and where.
  virtual bool PathMeets(const Vec3& a, const Vec3& b, const Vec3& from, Vec3& meet) = 0;
  virtual uint32_t FramesToMeeting(uint32_t player) = 0;        // to PathMeets' last point
};

}  // namespace pes::stop_second
