// 0x1406AF620 (motion table, number, speed) -> frames: how long a motion lasts at this frame rate, played at `speed`. The length is ten bits of its
// description, in halves of a sixtieth of a second (INF). Asked by 0x140705250.
#include <cstdint>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"

#define PES_FUNCTIONS(X) X(141E532D0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };

constexpr uint32_t kMotions = 4389;
constexpr uint64_t kMotionBytes = 912, kDescription = 0x18, kNoDescription = 0x1436F2430;

uint32_t Frames(PesState& s, uint64_t table, uint32_t number, float speed) {
  const uint64_t motion = number < kMotions ? At<uint64_t>(table) + kMotionBytes * number : At<uint64_t>(table + 8);
  uint64_t description = At<uint8_t>(motion) > 0 ? At<uint64_t>(motion + kDescription) : 0;
  if (description == 0) description = kNoDescription;
  const uint16_t length = (At<uint32_t>(description + 4) >> 10) & 1023;
  float rate = Call<float>(s, pes_fn_141E532D0);
  if (!(0.f < speed)) speed = 1.f;
  if (!(0.f < rate)) rate = Call<float>(s, pes_fn_141E532D0);
  rate /= 60.f;
  float frames = float(length);
  frames += frames;
  frames /= speed;
  frames *= rate;
  frames += 0.5f;
  return uint32_t(int64_t(frames));
}

void MotionFrames(PesState& s) {
  constexpr uint64_t kBelow = 0x38;  // a register and 0x30 bytes
  const uint64_t table = s.gpr[RCX];
  const uint32_t number = uint32_t(s.gpr[RDX]);
  const float speed = s.x_f32(2);
  s.gpr[RSP] -= kBelow;
  const uint32_t frames = Frames(s, table, number, speed);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = frames;
}

}  // namespace

PES_REPLACE_ANSWERS(1406AF620, MotionFrames, 4, {s.gpr[RSP], 8})
