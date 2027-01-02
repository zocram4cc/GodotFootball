// Between PES's match and rules.hpp: 0x140A6C270, asked by 0x14045CF30.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "rules.hpp"

void pes_fn_140A93070(PesState& s);

namespace {

using pes::At;
using pes::shape::AddressOf;
using pes::shape::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

constexpr uint64_t kHeight = 0x58, kPlace = 0xD0, kFacing = 236;

// (man, out, side) -> out
void Point(PesState& s) {
  constexpr uint64_t kBelow = 0x58;  // one register and 0x50 bytes
  const uint64_t man = s.gpr[RCX], out = s.gpr[RDX];
  const bool right = uint8_t(s.gpr[R8]) != 0;
  s.gpr[RSP] -= kBelow;
  const pes::side_point::Offset offset = pes::side_point::Of(At<float>(man + kHeight), right);
  Vec3 local{offset.x, offset.y, offset.z}, room{};
  const Vec3 base = At<const Vec3>(man + kPlace);
  const Vec3 turned = At<const Vec3>(
      pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A93070, man + kFacing, AddressOf(room), AddressOf(local)));
  At<Vec3>(out) = {base.x + turned.x, base.y + turned.y, base.z + turned.z};
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = out;
}

}  // namespace

PES_REPLACE_ANSWERS(140A6C270, Point, 8, {s.gpr[RDX], sizeof(Vec3)})
