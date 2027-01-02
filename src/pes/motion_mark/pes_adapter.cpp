// 0x1406B18C0 is (the motions, motion, key) -> 0 or 1.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "mark.hpp"

namespace {

using pes::At;

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8 };
constexpr uint32_t kMotions = 4389;
constexpr uint64_t kMotionBytes = 912, kOtherMotion = 0x08, kKeys = 0x0C, kKeyPointers = 0x208, kNoKey = 0x1436F2510;

class Asked : public pes::motion_mark::Match {
 public:
  explicit Asked(uint64_t motions) : motions_(motions) {}
  uint32_t KeyWord(uint32_t id, uint32_t key) override {
    const uint64_t motion = id < kMotions ? At<uint64_t>(motions_) + id * kMotionBytes : At<uint64_t>(motions_ + kOtherMotion);
    uint64_t record = kNoKey;
    if (key < At<uint8_t>(motion + kKeys)) {
      const uint64_t named = At<uint64_t>(motion + kKeyPointers + 8 * uint64_t(key));
      if (named != 0) record = named;
    }
    return At<uint32_t>(record);
  }

 private:
  const uint64_t motions_;
};

void Run(PesState& s) {
  Asked match(s.gpr[RCX]);
  s.gpr[RAX] = pes::motion_mark::Mark(match, uint32_t(s.gpr[RDX]), uint32_t(s.gpr[R8]));
}

}  // namespace

PES_REPLACE_ANSWERS(1406B18C0, Run, 4)
