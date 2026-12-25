// The man who takes a ball with his first touch, as PES's memory has him: what the adapters of the trap_* modules share.
#pragma once
#include <cstddef>
#include <cstdint>

#include "ball_flight/pes_memory.hpp"
#include "dice.hpp"
#include "pes_call.hpp"

void pes_fn_1406E6660(PesState& s);  // (body, ability) -> its points now
void pes_fn_1406EAD40(PesState& s);  // (body, skill) -> he has it
void pes_fn_141E5CA20(PesState& s);  // (registry, number) -> the constants of that number
void pes_fn_141E532D0(PesState& s);  // -> ticks a second
void pes_fn_14084B310(PesState& s);  // (motion, its variant) -> the motion's number

namespace pes::trap {

using ball_flight::Vec3;

inline constexpr uint64_t kMatchMain = 0x1436F3DC8, kMainMatch = 0x270, kMatchTick = 0x1198;
inline uint64_t Main() { return At<uint64_t>(kMatchMain); }
inline uint32_t Now() { return At<uint32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchTick); }

inline float TicksPerSecond(PesState& s) { return Call<float>(s, pes_fn_141E532D0); }

// The body of a man: PES's AnimePlayer. PES reads some of it through an interface of it at +0xAB8.
struct Body {
  uint8_t unknown_0000[8];
  Vec3 position, position_before;  // before: a tick ago
  float facing;
  uint8_t unknown_0024[0x2FC - 0x24];
  Vec3 steady_movement;            // metres a tick, PES's mean over the last ones
  uint8_t unknown_0308[0xAE0 - 0x308];
  uint16_t motion;
  uint8_t unknown_0AE2[0xBEC - 0xAE2];
  float plays_it_to;               // the direction he takes the ball in: his target lies there (0x1408626D0)
  uint8_t unknown_0BF0[0x2458 - 0xBF0];
  int8_t number;
  uint8_t unknown_2459[0x2471 - 0x2459];
  uint8_t motion_variant, motion_is_mirrored;
  uint8_t unknown_2473[0x247C - 0x2473];
  float facing_at_start;           // of the motion
  uint8_t unknown_2480[0x32D0 - 0x2480];
  Dice dice;
  uint8_t unknown_32E4[0x3758 - 0x32E4];
  float motion_speed;              // 1: as recorded
  uint8_t unknown_375C[0x3AC0 - 0x375C];
  uint64_t teams;
};
static_assert(offsetof(Body, facing) == 0x20 && offsetof(Body, steady_movement) == 0x2FC && offsetof(Body, motion) == 0xAE0 && offsetof(Body, plays_it_to) == 0xBEC &&
              offsetof(Body, number) == 0x2458 && offsetof(Body, motion_is_mirrored) == 0x2472 && offsetof(Body, facing_at_start) == 0x247C &&
              offsetof(Body, dice) == 0x32D0 && offsetof(Body, motion_speed) == 0x3758 && offsetof(Body, teams) == 0x3AC0);

// PES's action "trap", a part of the body.
struct Action {
  uint64_t table;
  Body* body;
};

// How he means to take the ball.
struct Plan {
  uint8_t unknown_00[8];
  int32_t kind;               // 1 and 2 lift the ball (INF)
  uint8_t unknown_0C;
  uint8_t unknown_0D[4];
  uint8_t sends_the_ball_up;  // INF
  uint8_t unknown_12[0x1C - 0x12];
  int32_t motion;
  uint8_t motion_is_mirrored, unknown_21[3];
  int32_t motion_variant;
  uint8_t unknown_28[0x64 - 0x28];
  int32_t moves_before, moves_after;
  int32_t unknown_6C, unknown_70;

  bool LiftsTheBall() const { return kind == 1 || kind == 2; }
};
static_assert(offsetof(Plan, sends_the_ball_up) == 0x11 && offsetof(Plan, motion) == 0x1C && offsetof(Plan, motion_variant) == 0x24 && offsetof(Plan, moves_before) == 0x64 && offsetof(Plan, unknown_70) == 0x70);

// The ball and where it will be, one place a tick.
struct Ball {
  uint8_t unknown_0000[0x88];
  struct Place {
    Vec3 at;
    uint8_t unknown_0C[0x28 - 0x0C];
  } track[250];
  uint8_t unknown_2798[0x2944 - 0x2798];
  float heading;

  // From one tick to the next: its movement at the touch.
  Vec3 MovementAtTheTouch() const {
    const Vec3 &now = track[0].at, &next = track[1].at;
    return {next.x - now.x, next.y - now.y, next.z - now.z};
  }
  float HeightAtTheTouch() const { return track[1].at.y; }
};
static_assert(offsetof(Ball, track) == 0x88 && sizeof(Ball::Place) == 0x28 && offsetof(Ball, heading) == 0x2944);

// trap.o of PES's constants, number 0x3E (docs/atlas/trap.md on branch Dt18Atlas). Its switches are bytes, on when they are not 0.
struct Constants {
  uint8_t unknown_000[0x38];
  float control_rate, weak_foot_costs;  // ballControlRate, ballControlWeekFootDownLimit
  int32_t at_target_after;              // ballForceDirect.blendStartAfterFrame, sixtieths of a second
  struct {                              // ballForceDirect.blendStartFrame.offsetPos_BEFORE_AFTER, metres
    float dash_dash, dash_idle, dash_run, idle_dash, idle_idle, idle_run, run_idle, run_run, run_dash;
  } ahead;
  struct {                              // ballForceDirect.blendStartSpeed
    float burst, dash_of_run, speed_0, speed_15, speed_28;
    uint8_t use;
  } by_speed;
  struct Stretch {
    float max, min, ratio;
  } burst;                              // ballForceDirect.burstSetting
  uint8_t unknown_08C[0xB4 - 0x8C];
  struct {                              // ballForceDirect.kickBasis.offsetPos
    float dash, idle, run;
  } ahead_for_a_kick;
  uint8_t unknown_0C0[4];
  Stretch run_dash;                     // ballForceDirect.runDashSetting
  uint8_t unknown_0D0[0xD8 - 0xD0];
  struct {                              // busyTrapControl
    float seconds;
    uint8_t own_passes_too;
    float turn_when_running, turn_when_standing;
    uint8_t use;
  } busy;
  uint32_t unknown_0EC;
  struct {                              // defenseTrap
    float ball_height, reach, ball_rises_kmh;
    uint8_t unknown_0C[0x1C - 0x0C];
    uint8_t use;
  } at_their_feet;
  struct {                              // hitAfterCancel, sixtieths of a second and points of Ball Control
    int32_t frame_range, frame_limit, ability_max, ability_min;
  } tied;
  uint8_t unknown_120[0x1B4 - 0x120];
  struct {                              // touchAfterSec
    float theirs, theirs_at_the_feet, mates, shot, fast_shot;
  } wait_s;
};
static_assert(offsetof(Constants, ahead) == 0x44 && offsetof(Constants, by_speed) == 0x68 && offsetof(Constants, burst) == 0x80 && offsetof(Constants, ahead_for_a_kick) == 0xB4 &&
              offsetof(Constants, run_dash) == 0xC4 && offsetof(Constants, busy) == 0xD8 && offsetof(Constants, at_their_feet) == 0xF0 && offsetof(Constants, tied) == 0x110 &&
              offsetof(Constants, wait_s) == 0x1B4);
inline const Constants& ConstantsOf(PesState& s) {
  constexpr uint64_t kRegistry = 0x1437F4808;
  constexpr int kTrap = 0x3E;
  return At<const Constants>(Call<uint64_t>(s, pes_fn_141E5CA20, At<uint64_t>(kRegistry), kTrap));
}

inline constexpr int kBallControl = 0x18, kWeakFootAccuracy = 0x26;
inline constexpr int kSombrero = 3;

inline uint64_t AddressOf(const auto& v) { return reinterpret_cast<uint64_t>(&v); }
inline int AbilityOf(PesState& s, const Body& body, int ability) { return Call<uint8_t>(s, pes_fn_1406E6660, AddressOf(body), ability); }
inline bool HasSkill(PesState& s, const Body& body, int skill) { return Call<bool>(s, pes_fn_1406EAD40, AddressOf(body), skill); }
inline int MotionOf(PesState& s, const Plan& plan) { return Call<int32_t>(s, pes_fn_14084B310, AddressOf(plan.motion), plan.motion_variant); }

}  // namespace pes::trap
