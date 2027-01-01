// Between PES's match and corner.hpp. 0x14211F930: (out, record, man) -> out. The record: the goal at +0, the man's angles at +0x20.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "corner.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A8F7C0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::Main;
using pes::shape::Vec3;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kBelow = 0x58;    // one register and 0x50 bytes
constexpr uint64_t kAngleAt = 0x70;  // in the caller's home slots, as PES has it
constexpr uint64_t kMainPitch = 0x2AA8, kPitchHalfLength = 0x0, kPitchGoalHalfWidth = 0x8, kPitchGoalHeight = 0xC, kTeamHeading = 0x250,
                   kGoal = 0x0, kGoalEnd = 0x14, kAngles = 0x20, kAngle = 0x38;

void GoalCorner(PesState& s) {
  using namespace pes::goal_corner;
  const uint64_t out = s.gpr[RCX], record = s.gpr[RDX];
  const int32_t man = int32_t(s.gpr[R8]);
  const int side = man >= 11 && man < 22 ? 1 : 0;
  s.gpr[RSP] -= kBelow;
  const uint64_t pitch = At<uint64_t>(Main() + kMainPitch);
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  const uint64_t goal = At<uint64_t>(record + kGoal);
  At<Vec3>(out) = Vec3{0.0f, 0.0f, 0.0f};
  const uint64_t angle = s.gpr[RSP] + kAngleAt;
  At<float>(angle) = At<float>(goal + kGoalEnd) == 1.0f ? 90.0f : 270.0f;
  CallFromPesFrame(s, pes_fn_140A8F7C0, out, angle, At<float>(pitch + kPitchHalfLength));
  const float heading = At<float>(team + kTeamHeading);
  const float his = At<float>(At<uint64_t>(record + kAngles) + kAngle);
  const float post = PostSide(his, heading, At<float>(At<uint64_t>(record + kGoal) + kGoalEnd));
  At<float>(out + 8) = Across(At<float>(pitch + kPitchGoalHalfWidth), post);
  At<float>(out + 4) = Height(At<float>(pitch + kPitchGoalHeight));
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = out;
}

}  // namespace

PES_REPLACE_ANSWERS(14211F930, GoalCorner, 8, {s.gpr[RCX], 12})
