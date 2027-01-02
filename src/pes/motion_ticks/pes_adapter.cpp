// (the motions, the motion, the speed, which entry) -> ticks.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "ticks.hpp"

void pes_fn_141E532D0(PesState& s);
void pes_fn_1406B10D0(PesState& s);

namespace {

using pes::At;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R9 = 9 };
constexpr uint64_t kFrame = 0x40, kNoEntry = 0x1436F23D8;
constexpr uint32_t kMotions = 4389;
constexpr uint64_t kMotionBytes = 912, kOtherMotion = 0x08, kEntries = 0x04, kEntry = 0x90;

void Ticks(PesState& s) {
  const uint64_t motions = s.gpr[RCX], entry_sp = s.gpr[RSP];
  const uint32_t motion = uint32_t(s.gpr[RDX]), which = uint32_t(s.gpr[R9]);
  const float speed = s.x_f32(2);
  const uint64_t record = motion < kMotions ? At<uint64_t>(motions) + motion * kMotionBytes : At<uint64_t>(motions + kOtherMotion);
  uint64_t entry = kNoEntry;
  if (which < At<uint8_t>(record + kEntries)) {
    entry = At<uint64_t>(record + kEntry + uint64_t(which) * 8);
    if (entry == 0) entry = kNoEntry;
  }
  const uint8_t frame = uint8_t((At<uint32_t>(entry) >> 13) + 2);
  s.gpr[RSP] = entry_sp - kFrame;
  float rate = pes::CallFromPesFrame<float>(s, pes_fn_141E532D0);
  if (0.0f >= rate) rate = pes::CallFromPesFrame<float>(s, pes_fn_141E532D0);
  s.gpr[RSP] = entry_sp;
  s.gpr[RAX] = pes::motion_ticks::Ticks(frame, speed, rate);
}

}  // namespace

PES_REPLACE_ANSWERS(1406B10D0, Ticks, 4)
