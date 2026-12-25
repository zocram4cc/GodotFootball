// Where PES chooses a moving man's motion. Everything here knows PES's calling convention; nothing else in this directory does. What is known of
// the choice: docs/re/pes-re-anim-select.md 2.
#include <cmath>

#include "../pes_replace.hpp"
#include "../runner_memory.hpp"
#include "direction.hpp"
#include "style.hpp"

// PES's functions these call.
#define PES_FUNCTIONS(X)                                                                                                                      \
  X(140A489F0) X(140A58550) X(142348F80) X(140A73E20) X(140A6CF70) X(140439E50) X(1404583B0) X(14043A020) X(1406E7380) X(140A57650) X(140A57710) \
  X(14042D470) X(141E532D0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::footwork;
using pes::At;
using pes::Call;
using pes::carrier::AddressOf;
using pes::carrier::Main;
using pes::runner::Request;
using pes::runner::Runner;
using pes::runner::RunnerOf;
using pes::runner::Style;
using pes::runner::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kMainScene = 0x1A8, kMatchPlay = 0x116C;
constexpr int kInPlay = 1;
constexpr int kAction74 = 74;  // the run up to a dead ball, INF
constexpr int kOrderRunFree = 2, kOrderDribble = 5, kOrderDelay = 0x33, kOrderPress = 0x34, kOrder_3E = 0x3E;
constexpr int kSprint = 3;

bool IsInPlay() { return At<int32_t>(At<uint64_t>(Main() + pes::carrier::kMainMatch) + kMatchPlay) == kInPlay; }

// The man a scene is about, a taker of a free kick for one, runs as in play.
bool IsAboutHim(PesState& s, const Runner& he) {
  const uint64_t scene = At<uint64_t>(Main() + kMainScene);
  if (Call<int>(s, pes_fn_142348F80, scene) != 0) return false;
  return At<int32_t>(Call<uint64_t>(s, pes_fn_140A73E20, scene)) == he.Number();
}

bool MaySpeedUp(int order) {
  switch (order) {
    case kOrderRunFree: case kOrderDribble: case kOrderDelay: case kOrderPress: case kOrder_3E: return true;
    default: return false;
  }
}

Ball BallInAMoment(PesState& s, const Runner& he) {
  constexpr float kFramesPerSecond = 60, kToNearest = 0.5f;
  constexpr int kNow = 1;
  const uint64_t ball = At<uint64_t>(Main() + pes::carrier::kMainBall);
  const int ticks = int(Call<float>(s, pes_fn_141E532D0) * kStyle.frames_ahead / kFramesPerSecond + kToNearest);
  const Vec3 place = At<Vec3>(Call<uint64_t>(s, pes_fn_140A6CF70, ball, ticks));
  const float z = he.Position().z - place.z, x = he.Position().x - place.x, facing = he.Facing();
  float way;
  Call(s, pes_fn_140439E50, AddressOf(way), AddressOf(he.Position()), AddressOf(place));
  Ball b = {.distance = std::sqrt(z * z + x * x), .height = place.y, .angle = Call<float>(s, pes_fn_1404583B0, AddressOf(facing), AddressOf(way))};
  b.speed_kmh = Call<float>(s, pes_fn_14042D470, Call<float>(s, pes_fn_140A57650, ball, kNow));
  b.way_off_his = Call<float>(s, pes_fn_14043A020, facing, Call<uint64_t>(s, pes_fn_140A57710, ball));
  return b;
}

// (runner, action, wanted pace, request, ., ., ., highest pace, turns)
void StyleOfARun(PesState& s) {
  constexpr uint64_t kSlot = 8, kHighestPace = 8 * kSlot, kTurns = 9 * kSlot;  // on the stack, above the return address
  const Runner he = RunnerOf(s.gpr[RCX]);
  const int action = int32_t(s.gpr[RDX]);
  const float wanted_pace = s.x_f32(2), highest_pace = At<float>(s.gpr[RSP] + kHighestPace);
  const bool turns = At<uint8_t>(s.gpr[RSP] + kTurns);
  const Request& request = At<Request>(s.gpr[R9]);

  const bool runs_up = action == kAction74, in_play = IsInPlay();
  const Choice choice = StyleWithoutTheBall({
      .out_of_play = (runs_up || !in_play) && !IsAboutHim(s, he),
      .runs_up = runs_up,
      .energy = he.IsPlayer() ? Call<uint8_t>(s, pes_fn_140A58550, Call<uint64_t>(s, pes_fn_140A489F0, Main(), he.Number())) : 100,
      .may_speed_up = !turns && MaySpeedUp(request.order),
      .sprints = request.gait == kSprint && request.by_gait,
      .pace = request.pace,
      .wanted_pace = wanted_pace,
      .highest_pace = highest_pace,
  });
  Style style = choice.style;
  if (choice.ball_decides && request.order == kOrderDribble && request.by_gait && in_play) {
    constexpr float kCentimetres = 100;
    if (IsAtHisFeet(BallInAMoment(s, he), Call<float>(s, pes_fn_1406E7380, he.at) / kCentimetres)) style = Style::kDribbles;
  }
  s.gpr[RAX] = uint32_t(style);
}

// (speed interface, turn, direction now, narrow)
void DirectionOfATurn(PesState& s) { s.gpr[RAX] = uint32_t(DirectionOf(s.x_f32(1), Direction(int32_t(s.gpr[R8])), uint8_t(s.gpr[R9]))); }

// (speed interface, gait as ordered)
void GaitOfAnOrder(PesState& s) { s.gpr[RAX] = uint32_t(GaitOfOrder(int32_t(s.gpr[RDX]))); }

}  // namespace

PES_REPLACE_ANSWERS(1406B9B20, DirectionOfATurn, 4)
PES_REPLACE_ANSWERS(1406B8DE0, GaitOfAnOrder, 4)
PES_REPLACE_ANSWERS(1406BA2F0, StyleOfARun, 4)
