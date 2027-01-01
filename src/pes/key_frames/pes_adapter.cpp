// 0x1406B1F00 is (the motions, motion, speed, key) -> frames.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "frames.hpp"

void pes_fn_141E532D0(PesState& s);

namespace {

using pes::At;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R9 = 9 };
constexpr uint32_t kMotions = 4389;
constexpr uint64_t kMotionBytes = 912, kOtherMotion = 0x08, kKeys = 0x06, kKeyPointers = 0xC8, kNoKey = 0x1436F23E8, kFrame = 0x40;

class Asked : public pes::key_frames::Match {
 public:
  Asked(PesState& s, uint64_t motions, uint16_t id, uint32_t key) : s_(s), motions_(motions), id_(id), key_(key) {}
  uint32_t KeyWord() override {
    const uint64_t motion = id_ < kMotions ? At<uint64_t>(motions_) + id_ * kMotionBytes : At<uint64_t>(motions_ + kOtherMotion);
    uint64_t record = kNoKey;
    if (key_ < At<uint8_t>(motion + kKeys)) {
      const uint64_t named = At<uint64_t>(motion + kKeyPointers + 8 * uint64_t(key_));
      if (named != 0) record = named;
    }
    return At<uint32_t>(record + 4);
  }
  float FpsAsFloat() override { return pes::CallFromPesFrame<float>(s_, pes_fn_141E532D0); }

 private:
  PesState& s_;
  const uint64_t motions_;
  const uint16_t id_;
  const uint32_t key_;
};

void Run(PesState& s) {
  const uint64_t motions = s.gpr[RCX], entry = s.gpr[RSP];
  const uint16_t id = uint16_t(s.gpr[RDX]);
  const float speed = s.x_f32(2);
  const uint32_t key = uint32_t(s.gpr[R9]);
  s.gpr[RSP] = entry - kFrame;
  Asked match(s, motions, id, key);
  const int32_t frames = pes::key_frames::FramesToKey(match, speed);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = uint32_t(frames);
}

}  // namespace

PES_REPLACE_ANSWERS(1406B1F00, Run, 4)
