// Between PES's match and cost.hpp (0x140A6DD30).
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "cost.hpp"

void pes_fn_140A48910(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x28;  // PES's stack below its caller's
constexpr uint64_t kPlayers = 0x1436F3DC8;
constexpr uint64_t kMotionTable = 0x1426484F0;  // in PES's program: a word of bits for each motion
constexpr uint64_t kAskOther = 0x00, kAskMarked = 0x10, kAskVector = 0x3C, kClipMotion = 0x01, kClipBits = 0x08;

class Touch {
 public:
  Touch(PesState& s, uint64_t ask) : s_(s), ask_(ask) {}

  int Other() const { return At<int32_t>(ask_ + kAskOther); }
  bool IsMarked() const { return At<uint8_t>(ask_ + kAskMarked) != 0; }
  int ClipMotion() {
    clip_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48910, At<uint64_t>(kPlayers), uint32_t(Other()));
    return At<int8_t>(clip_ + kClipMotion);
  }
  uint32_t MotionBits(int motion) const { return At<uint32_t>(kMotionTable + int64_t(motion) * 4); }
  uint32_t ClipBits() const { return At<uint32_t>(clip_ + kClipBits); }
  float VectorSquared() const {
    const float x = At<float>(ask_ + kAskVector), y = At<float>(ask_ + kAskVector + 4), z = At<float>(ask_ + kAskVector + 8);
    return x * x + y * y + z * z;
  }

 private:
  PesState& s_;
  const uint64_t ask_;
  uint64_t clip_ = 0;
};

// (the man, not read, the touch asked about) -> its worth
void TouchWorth(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  const int man = int32_t(s.gpr[RCX]);
  Touch touch(s, s.gpr[R8]);
  s.gpr[RSP] = entry - kFrame;
  const float worth = pes::touch_worth::Worth(touch, man);
  s.gpr[RSP] = entry;
  s.set_x_f32(0, worth);
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(140A6DD30, TouchWorth)
