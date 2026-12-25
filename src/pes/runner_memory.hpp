// A man on the move as PES's memory has him: what the adapters of the movement modules share. Two objects hold him. The match's own (`motion` in
// carrier_memory.hpp) has where he is and what he is about; the one here, PES's AnimePlayer, moves his body and remembers how he runs.
#pragma once
#include <cstddef>
#include <cstdint>

#include "carrier_memory.hpp"

namespace pes::runner {

using carrier::Vec3;

// What his body is doing between two decisions. PES's names, "MOVESTEP_...", 0x1425DD698.
enum class Step : uint8_t {
  kInit, kIdle, kIdleTurn, kRunLoop, kStepLoop, kStepLoopChange, kTurnStop, kGotoRun, kStop, kAccelerate, kDecelerate, kGotoStep, kRunTurnRun, kStepToRun,
  kRunToStep, kStepTurnRun, kRunTurnStep, kIdleOther, kRunTurnRunSlipdown, kStepTurnStep, kIdlePkPlayer, kIdlePkGoalkeeper, kTimingStep, kDemo
};

// Which of his motions fit the moment: near the ball he stays low and ready, far from it he moves at ease.
enum class Stance : int32_t { kNear, kNear1, kMid, kFar, kKeeperNear, kKeeperMid, kKeeperFar, kKeeperHoldsTheBall };
inline bool IsAtEase(Stance stance) { return stance == Stance::kFar || stance == Stance::kKeeperFar; }

// The styles of a run, PES's groups of motions it mixes one from. Named are those the rules ask for.
enum class Style : uint8_t { kPlain = 0, kJostles6 = 6, kJostles7 = 7, kDribbles = 8, kSpeedsUp = 10, kTired = 13, kOutOfPlay = 15, kJostles16 = 16 };
inline bool IsJostling(Style style) { return style == Style::kJostles6 || style == Style::kJostles7 || style == Style::kJostles16; }

// The AnimePlayer. PES reads most of this through two interfaces of it, at +0xAB8 and +0xAC0.
struct Runner {
  static constexpr uint64_t kMotion = 0xAE0, kMotionHasChanged = 0x375E, kHighestPaceOfTick = 0x3778, kHighestPace = 0x377C;

  uint64_t at;

  template <typename T>
  T& Field(uint64_t offset) const { return At<T>(at + offset); }

  const Vec3& Position() const { return Field<Vec3>(0x08); }
  const Vec3& PositionBefore() const { return Field<Vec3>(0x14); }  // a tick ago
  float Facing() const { return Field<float>(0x20); }
  const Vec3& SteadyMovement() const { return Field<Vec3>(0x2FC); }  // metres a tick, PES's mean over the last ones
  float Body() const { return At<float>(At<uint64_t>(Field<uint64_t>(0xA08) + 0xF0) + 0xC0); }  // beside PES's normal one
  int Action() const { return Field<int8_t>(0xAC9); }
  uint16_t Motion() const { return Field<uint16_t>(kMotion); }
  int Number() const { return Field<int8_t>(0x2458); }  // the officials come after the 22 players
  Step Does() const { return Field<Step>(0x245C); }
  Style RunsIn() const { return Field<Style>(0x27B1); }
  float& HighestPace() const { return Field<float>(kHighestPace); }
  int32_t& HighestPaceOfTick() const { return Field<int32_t>(kHighestPaceOfTick); }
  uint64_t Teams() const { return Field<uint64_t>(0x3AC0); }

  bool IsPlayer() const { return carrier::IsPlayer(uint32_t(Number())); }
  int Side() const { return carrier::SideOf(uint32_t(Number())); }
  int Place() const { return IsPlayer() ? Number() % carrier::kTeamSize : 0; }

  void Shows(uint16_t motion) const {
    if (motion == Motion()) return;
    Field<uint16_t>(kMotion) = motion;
    Field<uint8_t>(kMotionHasChanged) = 1;
  }
};
inline Runner RunnerOf(uint64_t at) { return {at}; }
// A function of an interface is given the interface.
inline Runner RunnerOfSpeedInterface(uint64_t at) { return {at - 0xAC0}; }
inline Runner RunnerOfBodyInterface(uint64_t at) { return {at - 0xAB8}; }

// Where he is to go and how, made new each tick, and what the rules make of it (PES keeps it on the stack of 0x1406B8340). Angles in degrees.
struct Request {
  Stance stance;
  float way_to_target, facing, way_to_look, moves;
  float turn_to_target, bend_to_target, turn_to_look;  // from where he faces; from where he moves; from where he faces to where he is to look
  int32_t direction_of_bend;
  int32_t gait;                // -1: none asked for
  float speed_kmh;
  uint8_t by_gait;             // the gait counts, not the speed
  uint8_t unknown_2D[0x2B];
  int32_t order;               // what he is about, as motion +0x5D0
  uint8_t unknown_5C[0x0C];
  float in_step_s, stays_s;    // how long he has been in his step, and how long he has to stay
  struct Run {
    uint8_t by_gait;
    float speed_kmh;
    Stance stance;
    int32_t gait;
    float unknown_10;
  } run, run_before;
  uint8_t mirrored;
  uint8_t unknown_99[0x1B];
  float idle_s, stays_idle_s;  // INF
  // What the rules decided. PES starts the motion after them.
  uint8_t changes_motion;
  int32_t motion;
  uint8_t shows_mirrored;
  float blend_s, begins_at_s;
  uint8_t unknown_D0[4];
  float playing;
  int32_t transition;
  int32_t mixed_style;         // a motion mixed in this style; kSingleMotion: only `motion`
  uint8_t changes_step;
  int32_t next_step;
  uint8_t unknown_E8[8];
  uint8_t turns_body;          // INF
  uint8_t unknown_F1[0x37];
  float pace, steps_per_second, step;  // the step he turns in his curve
  float lean_legs, lean_chest;
  float phase;                 // where in the stride a mixed run begins
  Style style;
};
static_assert(offsetof(Request, direction_of_bend) == 0x20 && offsetof(Request, by_gait) == 0x2C && offsetof(Request, order) == 0x58 && offsetof(Request, stays_s) == 0x6C && offsetof(Request, run) == 0x70 && offsetof(Request, run_before) == 0x84 && offsetof(Request, mirrored) == 0x98 &&
              offsetof(Request, idle_s) == 0xB4 && offsetof(Request, changes_motion) == 0xBC && offsetof(Request, blend_s) == 0xC8 && offsetof(Request, playing) == 0xD4 &&
              offsetof(Request, mixed_style) == 0xDC && offsetof(Request, next_step) == 0xE4 && offsetof(Request, turns_body) == 0xF0 &&
              offsetof(Request, pace) == 0x128 && offsetof(Request, lean_legs) == 0x134 && offsetof(Request, phase) == 0x13C && offsetof(Request, style) == 0x140);

}  // namespace pes::runner
