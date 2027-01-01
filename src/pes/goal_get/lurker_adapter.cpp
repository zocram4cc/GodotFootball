// PES's 0x14061EF90: (the run's context, the orders, the man who has or is kicking the ball) -> gives the side's lurker the goal-getting run (action
// 0x2A) ahead of everybody.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../runs/memory.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140A48910) X(140A62D90) X(140A48A30) X(14061E690) X(14061ECE0) X(14061E980) X(141E532D0) X(140A42940)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::runs::Context;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kLineKind = 0x8828, kMotion = 0x01, kMotionFrame = 0x1A, kMotionEnd = 0x1C;
constexpr int kLurker = 972, kGoalGetting = 0x2A, kLineOfTwo = 2, kHeading = 0x21 /* OPEN: a motion code */;
constexpr float kAlmostOver_s = 0.4f;

void Give(PesState& s, uint64_t context, uint64_t orders, uint32_t ball_man) {
  const Context& c = At<Context>(context);
  const auto record = [&] { return CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, At<uint64_t>(kMatchMain), ball_man); };
  const int motion = At<int8_t>(record() + kMotion);
  int k = 0;
  uint32_t lurker = 0;
  for (; k < 11; ++k) {
    lurker = uint32_t(c.side * 11 + k);
    if (CallFromPesFrame<uint32_t>(s, pes_fn_140A62D90, c.match_ai, lurker, 0) == kLurker) break;
  }
  if (k == 11) return;
  const int slot = lurker <= 21 ? int(lurker % 11) : 0;
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, At<uint64_t>(kMatchMain), c.side);
  if (At<int32_t>(team + kLineKind + 8 * slot) != kLineOfTwo) return;
  if (At<int32_t>(c.team + pes::runs::kTeamStates + 4 * k) == kGoalGetting) return;
  if (!CallFromPesFrame<bool>(s, pes_fn_14061E690, context, orders, lurker, ball_man)) return;
  if (CallFromPesFrame<bool>(s, pes_fn_14061ECE0, context, lurker)) return;
  if (motion != kHeading) {
    if (CallFromPesFrame<bool>(s, pes_fn_14061E980, context, lurker)) return;
  } else {
    const int32_t end = At<uint16_t>(record() + kMotionEnd);
    const int32_t left = end - At<uint16_t>(record() + kMotionFrame);
    const float fps = CallFromPesFrame<float>(s, pes_fn_141E532D0);
    if (left > int32_t(int64_t(fps * kAlmostOver_s + 0.5f))) return;
  }
  CallFromPesFrame(s, pes_fn_140A42940, orders, k, kGoalGetting);
}

void LurkerFirst(PesState& s) {
  const uint64_t context = s.gpr[RCX], orders = s.gpr[RDX];
  const uint32_t ball_man = uint32_t(s.gpr[R8]);
  if (ball_man > 21) return;
  s.gpr[RSP] -= 0x38;
  Give(s, context, orders, ball_man);
  s.gpr[RSP] += 0x38;
}

}  // namespace

PES_REPLACE(14061EF90, LurkerFirst)
