// 0x140653D50: (out, -, place, -, from, bounds) -> out. Where the line from `from` towards `place` meets the bounds (0x140A90FD0), if that is
// before the place; else out is {0, -1, 0}.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"

#define PES_FUNCTIONS(X) X(140439E50) X(140A8F7C0) X(140A90FD0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::Vec3;

enum Register { RAX = 0, RCX = 1, RSP = 4, R8 = 8 };
constexpr uint64_t kBelow = 0x58;  // one register and 0x50 bytes
constexpr uint64_t kFarAt = 0x20, kMetAt = 0x30, kAngleAt = 0x80;
constexpr float kFar_m = 200.0f, kTurn_deg = 360.0f;

float Square(const Vec3& a, const Vec3& b) {
  const float dx = a.x - b.x, dz = a.z - b.z;
  return dz * dz + dx * dx;
}

void LineOut(PesState& s) {
  const uint64_t out = s.gpr[RCX], place = s.gpr[R8];
  const uint64_t from = s.rd(s.gpr[RSP] + 0x28, 8), bounds = s.rd(s.gpr[RSP] + 0x30, 8);
  s.gpr[RSP] -= kBelow;
  const uint64_t far = s.gpr[RSP] + kFarAt, met = s.gpr[RSP] + kMetAt, angle = s.gpr[RSP] + kAngleAt;
  const uint64_t bearing = CallFromPesFrame<uint64_t>(s, pes_fn_140439E50, angle, from, place);
  float degrees = At<float>(bearing);
  At<Vec3>(far) = At<Vec3>(from);
  if (!(0.0f <= degrees)) degrees += kTurn_deg;
  else if (!(degrees < kTurn_deg)) degrees -= kTurn_deg;
  At<float>(angle) = degrees;
  CallFromPesFrame(s, pes_fn_140A8F7C0, far, angle, kFar_m);
  CallFromPesFrame(s, pes_fn_140A90FD0, met, from, far, bounds);
  const Vec3 hit = At<Vec3>(met);
  At<Vec3>(out) = Vec3{0.0f, -1.0f, 0.0f};
  if (hit.y >= 0.0f && !(Square(At<Vec3>(from), At<Vec3>(place)) <= Square(At<Vec3>(from), hit))) At<Vec3>(out) = hit;
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = out;
}

}  // namespace

PES_REPLACE_ANSWERS(140653D50, LineOut, 8, {s.gpr[RCX], 12})
