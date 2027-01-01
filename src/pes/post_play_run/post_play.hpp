// The post play, PES's run of a forward who shows for the ball with his back to goal, or waits for a cut-back or a long ball. No address of PES's
// here: the match is asked through Match (pes_adapter.cpp). README.md says what each rule is.
#pragma once
#include <cstdint>

#include "../vectors.hpp"
#include "numbers.hpp"

namespace pes::post_play {

inline constexpr uint32_t kPlayers = 22, kTeamSize = 11;  // a man's number from 22 on: nobody
inline constexpr int kPostPlayOrder = 0x2B;
enum class Role : int { kAttackingMidfielder = 6, kSecondStriker = 7, kStriker = 9 };
enum class Kind : uint8_t { kLayOff = 0, kCutBack = 1, kLongBall = 2 };

// Lines of the pitch, metres from the middle.
struct Pitch {
  float box_line, goal_area_half_width, box_edge;
};

// What is asked of the match for the side the manager works for: `Up` is metres towards the goal it attacks, `Across` metres off the middle line.
class Match {
 public:
  virtual int Side() const = 0;
  virtual Pitch ThePitch() = 0;
  virtual bool InPlay() = 0;
  virtual bool WeHaveTheBall() = 0;
  virtual bool PostPlayIsOn() = 0;                          // 0x140593290
  virtual bool IsUrgedOn(int which) = 0;                    // a grade of our man on the ball above 0 (OPEN which), 0x140A50250

  virtual float Up(uint32_t player) = 0;
  virtual float Across(uint32_t player) = 0;
  virtual float Facing(uint32_t player) = 0;
  virtual float BallUp() = 0;
  virtual float BallAcross() = 0;
  virtual float AttackHeading() = 0;
  virtual bool IsBeyond(uint32_t player, float margin) = 0;       // 0x140A4C720: the man against the ball
  virtual bool BallIsBeyond(uint32_t player, float margin) = 0;   // the ball against the man
  virtual bool IsPastHim(uint32_t carrier, uint32_t player, float margin) = 0;
  virtual bool HasTimeOnTheBall(uint32_t player, float margin) = 0;  // OPEN, 0x140A4C9A0

  virtual uint32_t Carrier() = 0;                           // PES's own, may be nobody
  virtual uint32_t ManOfTheBall() = 0;                      // by the analysis
  virtual uint32_t OurPasser() = 0;
  virtual float CarrierLoss(uint32_t player) = 0;           // OPEN, 0x1404C8E60
  virtual uint32_t MarkerOf(uint32_t player) = 0;
  virtual uint32_t InOrderOfRank(int side, int nth) = 0;    // the analysis' men of a side
  virtual uint32_t Keeper(int side) = 0;                    // OPEN, 0x140A62690
  virtual uint32_t OtherLeftOut(int side) = 0;              // OPEN, 0x140A62960
  virtual bool IsOnThePitch(uint32_t player) = 0;

  virtual int RoleHanded(uint32_t number) = 0;              // in the block the manager hands out
  virtual int RoleGiven(uint32_t number) = 0;               // in the block the run is asked with
  virtual bool HasStyle(uint32_t player, int style) = 0;
  virtual int Order(uint32_t number) = 0;
  virtual bool HasOrderGroup(int order) = 0;                // 0x140A40050
  virtual bool CrossWaits(uint32_t number) = 0;             // a byte of his note (OPEN)
  virtual Kind KindOfHisRun(uint32_t number) = 0;
  virtual uint32_t SinceLast(uint32_t player, int order) = 0;  // ticks
  virtual bool IsFree(uint32_t player) = 0;                 // priority gate: may be given the post play
  virtual bool MayStillTakePart(uint32_t player) = 0;
  virtual int Ability(uint32_t player, int which) = 0;
  virtual float Pressure(uint32_t player) = 0;              // OPEN, 0x14044E020

  virtual int Fps() = 0;
  virtual float FpsAsFloat() = 0;
  virtual float SpeedSquared(uint32_t player) = 0;          // along the ground, metres a tick
  virtual float PerTick(float kmh) = 0;                     // 0x14043C430
  virtual float PerTickToo(float kmh) = 0;                  // 0x1404C8DC0, PES's other conversion
  virtual float Course(uint32_t player) = 0;                // the bearing he runs
  virtual float Bearing(const Vec3& from, const Vec3& to) = 0;
  virtual Vec3 Place(uint32_t player) = 0;
  virtual Vec3 BallPlace() = 0;
  virtual float BearingBetween(uint32_t from, uint32_t to) = 0;
  virtual float Turn(float from, float to) = 0;             // signed degrees
  virtual bool IsCarrying(uint32_t player) = 0;             // his motion is one of carrying the ball, 0x140A6E150
  virtual int Motion(uint32_t player) = 0;
  virtual bool ManInCone(uint32_t of, const Vec3& at, float bearing, float cone, float reach) = 0;  // 0x140A53DA0
  virtual bool OpponentInCone(uint32_t of, float bearing, float cone, float reach, bool urged, bool close) = 0;  // 0x140A4E720
  virtual bool InTheLane(const Vec3& him, const Vec3& from, float bearing, float width, float reach) = 0;        // 0x140A8FF10
  virtual float DistanceSquared(uint32_t a, uint32_t b) = 0;
  virtual float NearestOpponent(uint32_t player, uint32_t& who) = 0;  // squared

  virtual bool EventIsAKickToHim(uint32_t player) = 0;      // the latest ball event is a pass or kick meant for him
  virtual int SinceEvent() = 0;                             // ticks
  virtual bool EventNames(uint32_t player) = 0;             // the latest event's target, whatever its kind
  virtual int RunAge(uint32_t number) = 0;
  virtual float DistanceToPasserSquared(uint32_t player) = 0;  // 0 if there is no man on the ball
};

uint32_t WhoMay(Match& m, const Numbers& n);                   // a bit per man of the side
bool ForACutBack(Match& m, uint32_t man, const Numbers& n);
bool ForALongBall(Match& m, uint32_t man, const Numbers& n);
float LayOffWorth(Match& m, uint32_t man, const Numbers& n);
float Nearness(Match& m, uint32_t man);                         // the worth of a man for any of the three
bool Stops(Match& m, uint32_t man, const Numbers& n);

}  // namespace pes::post_play
