// Where PES chooses a moving man's motion. Everything here knows PES's calling convention; nothing else in this directory does. What is known of
// the choice: docs/re/pes-re-anim-select.md 2.
#include <algorithm>
#include <cmath>

#include "../angles.hpp"
#include "../pes_replace.hpp"
#include "../runner_memory.hpp"
#include "../running/pace.hpp"
#include "direction.hpp"
#include "run_start.hpp"
#include "style.hpp"

// PES's functions these call.
#define PES_FUNCTIONS(X)                                                                                                                      \
  X(140A489F0) X(140A58550) X(142348F80) X(140A73E20) X(140A6CF70) X(140439E50) X(1404583B0) X(14043A020) X(1406E7380) X(140A57650) X(140A57710) \
  X(14042D470) X(141E532D0) X(141EB51A0) X(1404BCAD0)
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
using pes::runner::Stance;
using pes::runner::Step;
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

// In centimetres in PES.
float Height(PesState& s, const Runner& he) {
  constexpr float kCentimetres = 100;
  return Call<float>(s, pes_fn_1406E7380, he.at) / kCentimetres;
}

Style StyleOf(PesState& s, const Runner& he, int action, const Request& request, float wanted_pace, float highest_pace, bool turns) {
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
  const bool dribbles = request.order == kOrderDribble && request.by_gait && in_play;
  if (choice.ball_decides && dribbles && IsAtHisFeet(BallInAMoment(s, he), Height(s, he))) return Style::kDribbles;
  return choice.style;
}

// (runner, action, wanted pace, request, ., ., ., highest pace, turns)
void StyleOfARun(PesState& s) {
  constexpr uint64_t kSlot = 8, kHighestPace = 8 * kSlot, kTurns = 9 * kSlot;  // on the stack, above the return address
  const uint64_t stack = s.gpr[RSP];
  s.gpr[RAX] = uint32_t(StyleOf(s, RunnerOf(s.gpr[RCX]), int32_t(s.gpr[RDX]), At<Request>(s.gpr[R9]), s.x_f32(2), At<float>(stack + kHighestPace), At<uint8_t>(stack + kTurns)));
}

// --- A run begins

constexpr uint64_t kRunnerBodyWay = 0x28, kRunnerTurning = 0x4D0, kRunnerSkeleton = 0xA08, kRunnerSize = 0x3B18;

float PaceAskedFor(const Runner& he, Stance stance, int gait, bool by_gait, float speed_kmh) {
  using namespace pes::running;
  const bool may_stroll = IsAtEase(stance);
  if (by_gait || (Gait(gait) == Gait::kWalk && may_stroll)) return PaceOfGait(Gait(gait), may_stroll);
  return PaceOfSpeed(speed_kmh, he.Body(), may_stroll);
}

// To the side of him, as he faces.
float ToTheSide(PesState& s, const Runner& he, int joint) {
  Vec3 at;
  Call(s, pes_fn_141EB51A0, he.at, AddressOf(at), joint);
  at = {at.x - he.Position().x, at.y - he.Position().y, at.z - he.Position().z};
  Call(s, pes_fn_1404BCAD0, AddressOf(at), -he.Facing());
  return at.x;
}

Posture PostureOf(PesState& s, const Runner& he) {
  constexpr int kLeftFoot = 3, kRightFoot = 6, kHead = 10;  // INF, by where they are
  Vec3 head;
  Call(s, pes_fn_141EB51A0, he.at, AddressOf(head), kHead);
  return {.body_turn = pes::Signed(he.Field<float>(kRunnerBodyWay) - he.Facing()), .height = Height(s, he), .body = he.Field<float>(kRunnerSize), .head_height = head.y,
          .left_foot = ToTheSide(s, he, kLeftFoot), .right_foot = ToTheSide(s, he, kRightFoot)};
}

void MixARunOf(Request& request, Style style) {
  constexpr uint64_t kMotionsOfStyles = 0x1425DDCF0, kStyleBytes = 0x10, kMotionBytes = 4;
  request.changes_motion = 1;
  request.mixed_style = int32_t(style), request.style = style;
  request.motion = At<int32_t>(kMotionsOfStyles + uint64_t(style) * kStyleBytes + pes::running::MotionOfPace(request.pace) * kMotionBytes);
}

// He is already at speed, or his step has not told how fast he comes out of it.
bool KeepsThePaceOfHisStep(const Runner& he) { return he.Does() == Step::kGotoRun || he.Does() == Step::kTurnStop || he.Does() == Step::kStop; }

// (speed interface, request, foot, turns his body)
void StartsToRun(PesState& s) {
  const Runner he = pes::runner::RunnerOfSpeedInterface(s.gpr[RCX]);
  Request& request = At<Request>(s.gpr[RDX]);
  const Stride stride = StrideOf(int32_t(s.gpr[R8]));
  const uint8_t turns_body = uint8_t(s.gpr[R9]);

  request.run.gait = std::clamp(request.run.gait, 0, kSprint);
  request.run.speed_kmh = std::clamp(request.run.speed_kmh, kStart.speed_kmh.from, kStart.speed_kmh.to);
  if (!KeepsThePaceOfHisStep(he)) {
    const float pace = PaceAskedFor(he, request.stance, request.run.gait, request.run.by_gait, request.run.speed_kmh);
    request.pace = std::clamp(pace, 0.0f, he.HighestPace() * kStart.of_highest_pace);
  }
  const float wanted_pace = PaceAskedFor(he, request.stance, request.gait, request.by_gait, request.speed_kmh);
  MixARunOf(request, StyleOf(s, he, he.Action(), request, wanted_pace, he.HighestPace(), false));
  request.gait = std::clamp(request.gait, 0, kSprint);

  request.mirrored = request.shows_mirrored = stride.mirrored;
  request.phase = PhaseOf(stride);
  request.transition = 0;
  request.in_step_s = 0, request.stays_s = kStart.stays_s;
  request.idle_s = request.stays_idle_s = 0;
  request.run.unknown_10 = 0;
  request.run.stance = request.stance;
  request.changes_step = 1, request.next_step = int32_t(Step::kRunLoop);
  request.blend_s = IsReadyToRun(PostureOf(s, he)) ? kStart.blend_ready_s : kStart.blend_s;
  request.playing = 1, request.begins_at_s = 0;
  request.turns_body = turns_body;

  const uint64_t turning = he.at + kRunnerTurning, begin_anew = At<uint64_t>(turning) + sizeof(uint64_t);
  Call(s, pes_dispatch_lookup(At<uint64_t>(begin_anew)).fn, turning, he.Field<uint64_t>(kRunnerSkeleton));
}

// (speed interface, turn, direction now, narrow)
void DirectionOfATurn(PesState& s) { s.gpr[RAX] = uint32_t(DirectionOf(s.x_f32(1), Direction(int32_t(s.gpr[R8])), uint8_t(s.gpr[R9]))); }

// (speed interface, gait as ordered)
void GaitOfAnOrder(PesState& s) { s.gpr[RAX] = uint32_t(GaitOfOrder(int32_t(s.gpr[RDX]))); }

}  // namespace

PES_REPLACE_ANSWERS(1406B9B20, DirectionOfATurn, 4)
PES_REPLACE_ANSWERS(1406B8DE0, GaitOfAnOrder, 4)
PES_REPLACE_ANSWERS(1406BA2F0, StyleOfARun, 4)
PES_REPLACE(1406D2030, StartsToRun, {s.gpr[RDX], sizeof(Request)})
