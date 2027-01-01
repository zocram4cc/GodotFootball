// Between PES's match and a walker's path. 0x140A75C40: (path, mover, velocity) -> how far he has got.
// The path: index at +3, count at +4, points of twelve bytes, its aim at +0x548. The mover: goal at +0x20, body at +8.
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X) X(141E532D0) X(140A6C6D0) X(140A92D40) X(140A760E0) X(140A76920)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::Vec3;
using namespace pes::path_step;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kBelow = 0xD8;  // five registers and 0xB0 bytes
constexpr uint64_t kSpeedAt = 0xE8, kTurnedAt = 0x40, kTurned2At = 0x30;
constexpr uint64_t kIndex = 3, kCount = 4, kFirstPoint = 8, kPointBytes = 12, kAim = 0x548, kAimFlag = 0x54C, kBody = 8, kGoal = 0x20,
                   kMayStop = 0x2C, kMayRepath = 0x2D, kHeldFlag = 0x30, kMoverAims = 0x150, kBodyAt = 0x55C;

float Flat(const Vec3& a, const Vec3& b) {
  const float dx = a.x - b.x, dz = a.z - b.z;
  return std::sqrt(dz * dz + dx * dx);
}

int Step(PesState& s, uint64_t path, uint64_t mover, uint64_t velocity) {
  const Vec3 v = At<Vec3>(velocity);
  float& speed = At<float>(s.gpr[RSP] + kSpeedAt);
  speed = std::sqrt(v.y * v.y + v.x * v.x + v.z * v.z);
  if (!(kSlowest <= speed)) speed = kSlowest;
  const uint64_t body = At<uint64_t>(mover + kBody), at = body + kBodyAt;
  const float left = Flat(At<Vec3>(at), At<Vec3>(mover + kGoal));
  if (At<uint8_t>(mover + kHeldFlag) != 0) return kHeld;

  const uint64_t turned = s.gpr[RSP] + kTurnedAt;
  float step = kHeadingStep / CallFromPesFrame<float>(s, pes_fn_141E532D0);
  CallFromPesFrame(s, pes_fn_140A6C6D0, body, turned, step);
  // Two angles PES works out and drops.
  const Vec3 aim = At<Vec3>(path + kAim), me = At<Vec3>(at);
  if (!(aim.z == me.z && aim.x == me.x)) CallFromPesFrame(s, pes_fn_140A92D40, aim.x - me.x, aim.z - me.z);
  if (!(At<float>(turned + 8) == 0.0f && At<float>(turned) == 0.0f))
    CallFromPesFrame(s, pes_fn_140A92D40, At<float>(turned), At<float>(turned + 8));

  const uint8_t count = At<uint8_t>(path + kCount);
  const auto point = [&] {
    const uint8_t n = At<uint8_t>(path + kCount);
    return At<Vec3>(n == 0 ? path + kFirstPoint : path + (uint64_t(n) + 1) * kPointBytes);
  };
  if (count != 0) {
    bool past = false;
    if (At<uint8_t>(mover + kMayRepath) != 0 && At<uint8_t>(path + kIndex) == count - 1 &&
        !(kNearEnd <= CallFromPesFrame<float>(s, pes_fn_140A760E0, path, at)))
      past = Flat(At<Vec3>(mover + kGoal), point()) > kOffGoal;
    if (At<uint8_t>(mover + kMayStop) == 0) return kThere;
    if (!past && Flat(point(), At<Vec3>(mover + kGoal)) <= speed * kHalfStep) {
      step = kHeadingStep / CallFromPesFrame<float>(s, pes_fn_141E532D0);
      const uint64_t turned2 = CallFromPesFrame<uint64_t>(s, pes_fn_140A6C6D0, body, s.gpr[RSP] + kTurned2At, step);
      return CallFromPesFrame<bool>(s, pes_fn_140A76920, path, mover, at, turned2, velocity, s.gpr[RSP] + kSpeedAt) ? kThere : kGoing;
    }
    return kArrived > left ? kThere : kNotThere;
  }

  const auto stand = [&] {
    if (kOnSpot > left) {
      At<Vec3>(path + kFirstPoint) = At<Vec3>(at);
      At<uint32_t>(path + kFirstPoint + 4) = 0;
    }
  };
  float off = left;
  if (At<float>(path + kAimFlag) < 0.0f || At<uint8_t>(At<uint64_t>(mover) + kMoverAims) == 0) {
    stand();
  } else {
    const float aimed = Flat(At<Vec3>(path + kAim), At<Vec3>(mover + kGoal));
    if (kSameAim <= aimed) stand();
    else off = Flat(At<Vec3>(mover + kGoal), At<Vec3>(path + kAim));
  }
  if (kSameAim >= off) return kGoing;
  if (off > speed) return kArrived > left ? kThere : kNotThere;
  return kClose;
}

void PathStep(PesState& s) {
  const uint64_t path = s.gpr[RCX], mover = s.gpr[RDX], velocity = s.gpr[R8];
  s.gpr[RSP] -= kBelow;
  const int answer = Step(s, path, mover, velocity);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = uint32_t(answer);
}

}  // namespace

PES_REPLACE_ANSWERS(140A75C40, PathStep, 4, {s.gpr[RCX] + kFirstPoint, 12})
