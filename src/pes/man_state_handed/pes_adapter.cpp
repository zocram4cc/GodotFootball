// PES 0x14058BBE0 (asked by 0x1409F6A80): 0x14058BD90 is handed its caller's arguments with the man's velocity, facing, place and what
// 0x140A75BE0 says of him. OPEN: what 0x14058BD90 does with them.
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"

#define PES_FUNCTIONS(X) X(140A48A10) X(140A75BE0) X(141E532D0) X(140A6C6D0) X(14058BD90)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum Register { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr float kLimitHanded = 0.6944444179534912f;  // over the frame rate, to 0x140A6C6D0; OPEN
constexpr uint64_t kMotionFacing = 0x554;

// (a, b, c, d, fifth, sixth, who, eighth)
void Hand(PesState& s) {
  constexpr uint64_t kBelow = 0xA8;  // three registers and 144 bytes
  const uint64_t a = s.gpr[RCX], b = s.gpr[RDX], c = s.gpr[R8], d = s.gpr[R9], entry = s.gpr[RSP];
  const uint64_t fifth = s.rd(entry + 0x28, 8), sixth = s.rd(entry + 0x30, 8), who = s.rd(entry + 0x38, 8), eighth = s.rd(entry + 0x40, 8);
  s.gpr[RSP] -= kBelow;
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, At<uint64_t>(kMatchMain), At<uint32_t>(who + 4));
  const uint32_t said = CallFromPesFrame<uint32_t>(s, pes_fn_140A75BE0, body);
  const float facing = At<float>(body + kMotionFacing);
  At<uint32_t>(entry + 0x38) = said;  // PES lays it into the seventh argument's place
  alignas(16) uint32_t room[4] = {};
  const float limit = kLimitHanded / CallFromPesFrame<float>(s, pes_fn_141E532D0);
  const uint64_t velocity =
      CallFromPesFrame<uint64_t>(s, pes_fn_140A6C6D0, body, reinterpret_cast<uint64_t>(&room[1]), limit);
  CallFromPesFrame(s, pes_fn_14058BD90, a, b, reinterpret_cast<uint64_t>(room), body + kMotionPosition, velocity, facing, entry + 0x38, c, d,
                   fifth, sixth, who, eighth);
  s.gpr[RSP] += kBelow;
}

}  // namespace

PES_REPLACE_ORDERS(14058BBE0, Hand, {s.gpr[4] + 0x38, 4})  // the seventh argument's place, in the caller's frame
