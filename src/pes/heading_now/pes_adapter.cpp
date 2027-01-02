// (answer, _, the man) -> the answer. PES also works out the way he moves (0x140A6C6D0, 0x140A92D40) and never uses it.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "heading.hpp"

void pes_fn_140638FB0(PesState& s);

namespace {

using pes::At;

enum { RAX = 0, RCX = 1, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x80, kTurnsTo = 0x124, kFlag = 0x40;

void Heading(PesState& s) {
  const uint64_t answer = s.gpr[RCX], entry = s.gpr[RSP];
  const uint32_t man = uint32_t(s.gpr[R8]);
  s.gpr[RSP] = entry - kFrame;
  const pes::touch::Doing& doing = pes::touch::DoingOf(s, man);
  const uint64_t at = pes::touch::AddressOf(doing);
  const pes::touch::Motion& motion = pes::touch::MotionOf(s, man);
  const float heading = pes::heading_now::Heading(motion.facing, At<float>(at + kTurnsTo), At<uint8_t>(at + kFlag), doing.frame,
                                                  At<uint16_t>(at + 0x1C));
  s.gpr[RSP] = entry;
  At<float>(answer) = heading;
  s.gpr[RAX] = answer;
}

}  // namespace

PES_REPLACE_ANSWERS(140638FB0, Heading, 8, {s.gpr[RCX], 4})
