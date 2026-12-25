// HCA, CRI's wave codec, as this game's sound banks hold it (docs/ports/pes-port-MatchAudio.md).
#pragma once

#include <cstdint>
#include <memory>
#include <span>
#include <string>

namespace pes {

// An HCA 2.0 wave without a cipher, which is what this game's sound banks hold, decoded a block at a time. The bytes must outlive it.
class HcaWave {
 public:
  static constexpr int kBlockFrames = 1024, kMaxChannels = 4;
  HcaWave();
  HcaWave(HcaWave&&) noexcept;
  HcaWave& operator=(HcaWave&&) noexcept;
  ~HcaWave();
  bool Open(std::span<const uint8_t> hca, std::string* error);
  // out: kBlockFrames frames of `channels` interleaved samples, 1 full scale. Each block overlaps the one decoded before it: after a jump, the
  // block ahead of the wanted one goes first. false: a damaged block.
  bool Block(int block, float* out);

  int channels = 0, rate = 0, blocks = 0;
  int delay = 0;                         // frames at the start of block 0 that are not of the wave
  int64_t frames = 0;                    // of the wave
  int64_t loop_begin = 0, loop_end = 0;  // in its frames; loop_end 0: it does not loop

 private:
  struct State;
  std::unique_ptr<State> state_;
};

}  // namespace pes
