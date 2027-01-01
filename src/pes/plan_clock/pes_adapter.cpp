// 0x14211E210 (rcx a man's plans, rdx the context): how long the plan he is on has stood. The kind of the plan says what it is now (its virtual at
// +0x30); the count starts anew, and the place is noted, when that changes or the context asks for it. UNPROVEN: not built, not compared.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "../translated/pes_dispatch.hpp"

void pes_fn_14211CA80(PesState& s);
void pes_fn_140A48A10(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RCX = 1, RDX = 2, RSP = 4 };
// The plans.
constexpr uint64_t kPlan = 0xA0, kTimes = 0xA4, kPlace = 0xA8, kNow = 0xC4, kBefore = 0xC8, kWritten = 0xCC;
// The plan's table and the context.
constexpr uint64_t kSays = 0x30, kContextMan = 0x08, kContextAgain = 0x10, kAgain = 0x08;
constexpr uint64_t kStack = 0x28;

void Count(PesState& s, uint64_t plans, uint64_t context) {
  int32_t now = At<int32_t>(plans + kNow);
  const uint64_t plan = CallFromPesFrame<uint64_t>(s, pes_fn_14211CA80, plans, At<uint32_t>(plans + kPlan));
  if (plan) now = CallFromPesFrame<int32_t>(s, pes_dispatch_lookup(At<uint64_t>(At<uint64_t>(plan) + kSays)).fn, plan, context);
  ++At<int32_t>(plans + kTimes);
  if (At<int32_t>(plans + kNow) == now && At<int32_t>(At<uint64_t>(context + kContextAgain) + kAgain) == 0) return;
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), At<uint32_t>(At<uint64_t>(context + kContextMan)));
  At<Vec3>(plans + kPlace) = At<Vec3>(body + 0x55C);
  At<int32_t>(plans + kBefore) = At<int32_t>(plans + kNow);
  At<int32_t>(plans + kNow) = now;
  At<int32_t>(plans + kTimes) = 0;
}

void Clock(PesState& s) {
  const uint64_t plans = s.gpr[RCX], context = s.gpr[RDX], entry = s.gpr[RSP];
  s.gpr[RSP] = entry - kStack;
  Count(s, plans, context);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(14211E210, Clock, {s.gpr[RCX] + kTimes, kWritten - kTimes})
