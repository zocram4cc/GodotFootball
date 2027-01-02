// Between PES's match and velocity.hpp: 0x140A6C6D0, (his motion, where to put it, the speed) -> where it was put.
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "velocity.hpp"

void pes_fn_140A8F7C0(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::carrier::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0x38, kBuiltBelow = 0x18, kFacing = 0x554, kVelocity = 0x574, kState = 0x5B0;

void ManVelocity(PesState& s) {
  const uint64_t entry = s.gpr[RSP], motion = s.gpr[RCX], out = s.gpr[RDX];
  const float speed = s.x_f32(2);
  s.gpr[RSP] = entry - kFrame;
  const Vec3 own = At<Vec3>(motion + kVelocity);
  if (pes::man_velocity::GoesTheWayHeFaces(At<int32_t>(motion + kState), own.x, own.z, speed)) {
    At<Vec3>(entry - kBuiltBelow) = Vec3{};
    CallFromPesFrame(s, pes_fn_140A8F7C0, entry - kBuiltBelow, motion + kFacing, speed);
    At<Vec3>(out) = At<Vec3>(entry - kBuiltBelow);
  } else {
    At<Vec3>(out) = own;
  }
  s.gpr[RSP] = entry;
  s.gpr[RAX] = out;
}

}  // namespace

PES_REPLACE_ANSWERS(140A6C6D0, ManVelocity, 8, {s.gpr[RDX], sizeof(Vec3)})
