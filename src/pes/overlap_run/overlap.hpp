// The overlap, PES's run by a full back or wide man round the man on the ball. No address of PES's here: the match is asked through Match
// (pes_adapter.cpp). README.md says what each rule is.
#pragma once
#include <cstdint>

#include "../vectors.hpp"
#include "numbers.hpp"

namespace pes::overlap_run {

inline constexpr uint32_t kPlayers = 22, kTeamSize = 11;  // a man's number from 22 on: nobody
enum class Role : int { kFullBack = 2, kSideMidfielder = 5, kWinger = 8 };
inline constexpr int kOverlapOrder = 0x27;

// Lines of the pitch, metres from the middle.
struct Pitch {
  float half_width, goal_area_line, box_half_width, box_line, goal_area_half_width;
};

// What is asked of the match, seen by one side: `Up` is metres towards the goal that side attacks, `Across` metres off the middle line.
class Match {
 public:
  virtual int Side() const = 0;
  virtual Pitch ThePitch() = 0;
  virtual bool SwitchedOn() = 0;                     // PES's own switch for this run
  virtual bool InPlay() = 0;
  virtual bool IsAThrowIn() = 0;
  virtual bool WeHaveTheBall() = 0;

  virtual float Up(uint32_t player) = 0;
  virtual float Across(uint32_t player) = 0;
  virtual float Facing(uint32_t player) = 0;
  virtual float ForwardBearingOf(uint32_t player) = 0;     // 0x140439F90
  virtual float FacingOffItsBearing(uint32_t player) = 0;  // degrees between his facing and 0x140439F90's bearing of him
  virtual float OffOurAttack(uint32_t player) = 0;         // degrees between the way he runs and our attack
  virtual Vec3 Velocity(uint32_t player) = 0;        // metres a tick
  virtual float PerTick(float kmh) = 0;
  virtual int Fps() = 0;
  virtual float BallUp() = 0;
  virtual float BallAcross() = 0;
  virtual float TheirLineUp() = 0;                   // of the other side's back line
  virtual float AttackHeading() = 0;
  virtual bool IsPastTheBall(uint32_t player, float margin) = 0;  // 0x140A4C720
  virtual bool IsPastTheBoxLine(uint32_t player) = 0;

  virtual bool IsOnThePitch(uint32_t player) = 0;
  virtual bool IsTakingAPass(uint32_t player) = 0;
  virtual bool IsDown(uint32_t player) = 0;
  virtual bool IsBeingPassedTo(uint32_t player) = 0;       // the way to him is free, 0x1405A7FE0
  virtual bool IsOrdered(int instruction, uint32_t whom) = 0;
  virtual Role RoleOf(uint32_t player) = 0;
  virtual bool IsOffensiveFullBack(uint32_t player) = 0;
  virtual bool IsDefensiveFullBack(uint32_t player) = 0;
  virtual bool IsFullBackFinisher(uint32_t player) = 0;
  virtual bool IsRobertoCarlos(uint32_t player) = 0;       // or a Storming Full-back
  virtual bool IsTheFalseFullBack(uint32_t player) = 0;
  virtual bool IsTheOverlapper(uint32_t player) = 0;       // the man the team names for it
  virtual bool IsTheSidesManForTheBall(uint32_t player) = 0;
  virtual int MarkingKind(uint32_t player) = 0;            // OPEN, 0x140A58320
  virtual int AttackLevel() = 0;
  virtual bool CounterKeepsHimBack() = 0;                  // OPEN: tactic 0 set, team flag +0xB6DF, their +0xA50C clear
  virtual int CounterState() = 0;                          // the team's +0xA508 (OPEN what its values say)
  virtual int CarrierGrade() = 0;                          // OPEN which, 0x140A50250
  virtual bool IsCrowdedOut(uint32_t player) = 0;          // OPEN, 0x1405A2F40
  virtual bool IsHeldBack(uint32_t player) = 0;            // OPEN, 0x1405A40A0
  virtual bool AnotherRunHasTheFlank() = 0;                // OPEN, 0x1405A2540 asked of the overlap
  virtual bool MayStillTakePart(uint32_t player) = 0;      // 0x1405A4830
  virtual bool HasTimeOnTheBall(uint32_t player, float margin) = 0;  // OPEN, 0x140A4C9A0

  virtual uint32_t OurPasser() = 0;                  // our side's man on the ball, may be nobody
  virtual uint32_t Carrier() = 0;                    // PES's own, may be nobody
  virtual uint32_t SideOfTheBall() = 0;              // the man on the ball by the analysis, may be nobody
  virtual void LookForACarrier() = 0;                // PES asks and does nothing with the answer
  virtual bool EventIsAKickToHim(uint32_t player) = 0;  // the latest ball event is a kick or pass meant for him
  virtual bool EventWasAPass() = 0;                     // of that event, its kind 2
  virtual int SinceEvent() = 0;                         // ticks
  virtual bool EventWasThisKind(int kind, int detail) = 0;  // the latest ball event (OPEN what the numbers say)

  virtual float BearingBetween(uint32_t from, uint32_t to) = 0;
  virtual float AngleBetween(float a, float b) = 0;        // degrees, never negative
  virtual float Turn(float from, float to) = 0;            // signed
  virtual float Atan2(float across, float along) = 0;
  virtual float DistanceBetween(uint32_t a, uint32_t b) = 0;

  virtual int RunAge(uint32_t man) = 0;                     // ticks since his present order began
  virtual uint8_t NoteWaits(uint32_t number) = 0;           // two bytes of the note taken with his run (OPEN)
  virtual int32_t NoteTimed(uint32_t number) = 0;
  virtual bool HasAConcept(uint32_t number) = 0;
  virtual int Order(uint32_t number) = 0;                   // the order each man of the side carries out
  virtual int OrderNow(uint32_t number) = 0;                // the same in the block the manager hands out
  virtual bool IsFreeFor(uint32_t number, uint32_t player) = 0;  // the priority gate: nothing of his counts for more
  virtual bool IsInPassSupport(uint32_t number) = 0;        // supporting a pass with a concept of his
  virtual int Lane(uint32_t player) = 0;                    // of the pitch across, 0x140A4D2C0
  virtual int LaneBefore(uint32_t player) = 0;              // of where he was
  virtual int TeamLane() = 0;                               // the team's +0xB824
  virtual bool HasAFreeConcept(uint32_t number) = 0;        // in the block the manager hands out: none, and nobody has passed
  virtual bool MayBeOnARun(int order) = 0;                  // 0x1405A4790
  virtual float MakingForAcross(uint32_t player) = 0;       // the spot he is making for
  virtual uint32_t MateNearby(uint32_t player, int rank) = 0;  // of his side, nearest to him first
};

bool MustStop(Match& m, uint32_t man, const Numbers& n);
bool FitToSetOff(Match& m, uint32_t man, uint32_t on_ball, bool freed, const Numbers& n);
bool CanBeUsed(Match& m, uint32_t man, uint32_t on_ball, const Numbers& n);
bool ByTheCornerOfTheBox(Match& m, uint32_t man, const Numbers& n);
bool FarPostIsTaken(Match& m, uint32_t man);

// The choice: nobody at all, the man who goes (his number in the team, or -1), and whether he goes inside.
bool NobodyGoes(Match& m, uint32_t on_ball, bool at_a_throw, int limit, const Numbers& n);
int WhoGoes(Match& m, uint32_t on_ball, bool at_a_throw, const Numbers& n);
bool GoesInside(Match& m, uint32_t man, uint32_t on_ball, const Numbers& n);

bool Stops(Match& m, uint32_t man, const Numbers& n);

}  // namespace pes::overlap_run
