// 0x140A902D0 (out[2], point, centre, radius) -> al: the two places where a line from the point touches the circle about the centre, over the
// ground; asked by 0x14212DC80. No, when the point is inside the circle. Its only number is radians to degrees.
#include <cmath>
#include <cstdint>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"

#define PES_FUNCTIONS(X) X(140A92D40) X(140439E50) X(140470D00) X(140470D60) X(140A8F7C0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

constexpr float kDegrees = 57.2957763671875f;

void Put(uint64_t where, uint64_t from) {
  if (where != from) At<Vec3>(where) = At<Vec3>(from);
}

bool TouchingPoints(PesState& s, uint64_t out, uint64_t point, uint64_t centre, float radius) {
  const float dz = At<float>(point + 8) - At<float>(centre + 8), dx = At<float>(point) - At<float>(centre);
  const float distance = std::sqrt(dz * dz + dx * dx);
  if (radius > distance) return false;
  if (distance == radius) {  // the point is on the circle: both are the point
    Put(out, point);
    Put(out + 12, point);
    return true;
  }
  const float leg = std::sqrt(distance * distance - radius * radius);
  const float open = Call<float>(s, pes_fn_140A92D40, leg, radius) * kDegrees;
  float to_point = 0.f, turned = 0.f;
  Call(s, pes_fn_140439E50, AddressOf(to_point), centre, point);
  Put(out, centre);
  uint64_t way = Call<uint64_t>(s, pes_fn_140470D00, AddressOf(to_point), AddressOf(turned), open);
  Call(s, pes_fn_140A8F7C0, out, way, radius);
  Put(out + 12, centre);
  way = Call<uint64_t>(s, pes_fn_140470D60, AddressOf(to_point), AddressOf(turned), open);
  Call(s, pes_fn_140A8F7C0, out + 12, way, radius);
  return true;
}

void Asked(PesState& s) {
  constexpr uint64_t kBelow = 0x48;  // a register and 0x40 bytes
  const uint64_t out = s.gpr[RCX], point = s.gpr[RDX], centre = s.gpr[R8];
  const float radius = s.x_f32(3);
  s.gpr[RSP] -= kBelow;
  const bool answer = TouchingPoints(s, out, point, centre, radius);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = answer;
}

}  // namespace

PES_REPLACE_ANSWERS(140A902D0, Asked, 1, {s.gpr[RCX], 24})
