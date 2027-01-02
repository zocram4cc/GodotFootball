// Between PES's match and point.hpp.
#include <cstddef>

#include "../pes_replace.hpp"
#include "point.hpp"

namespace {

using pes::At;
using pes::carrier::Vec3;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFifth = 0x28;  // the fifth argument, above the return address and the four home slots

// (frames, asker, point, to the ball, to a spot) -> whether
void Block(PesState& s) {
  constexpr uint64_t kBelow = 0x568;  // eight registers and 0x528 bytes
  int32_t& frames = At<int32_t>(s.gpr[RCX]);
  const uint64_t asker = s.gpr[RDX];
  Vec3& point = At<Vec3>(s.gpr[R8]);
  uint8_t& to_the_ball = At<uint8_t>(s.gpr[R9]);
  uint8_t& to_a_spot = At<uint8_t>(s.rd(s.gpr[RSP] + kFifth, 8));
  s.gpr[RSP] -= kBelow;
  const bool found = pes::keeper_block_point::Find(s, frames, asker, point, to_the_ball, to_a_spot);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = found;
}

}  // namespace

PES_REPLACE_ANSWERS(14058CF90, Block, 1, {s.gpr[RCX], 4}, {s.gpr[R8], sizeof(Vec3)}, {s.gpr[R9], 1}, {s.rd(s.gpr[RSP] + kFifth, 8), 1})
