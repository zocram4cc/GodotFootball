#include "gdext/pes_sound_stream.hpp"

#include <algorithm>
#include <godot_cpp/variant/utility_functions.hpp>

namespace godot {

void PesSoundStream::set(std::shared_ptr<const pes::SoundBank> bank, std::span<const uint8_t> hca, int delay_ms, bool loop, bool whole,
                         const pes::SoundRoute& route) {
  bank_ = std::move(bank), hca_ = hca, delay_ms_ = delay_ms, loop_ = loop, whole_ = whole, attack_ms_ = route.attack_ms, envelopes_ = route.envelopes;
}

Ref<AudioStreamPlayback> PesSoundStream::_instantiate_playback() const {
  Ref<PesSoundPlayback> playback;
  playback.instantiate();
  if (!playback->open(Ref<PesSoundStream>(const_cast<PesSoundStream*>(this)))) return {};
  return playback;
}

bool PesSoundPlayback::open(const Ref<PesSoundStream>& stream) {
  stream_ = stream;
  std::string error;
  if (!wave_.Open(stream->hca_, &error)) {
    UtilityFunctions::push_warning(String("PES's sounds: ") + error.c_str());
    return false;
  }
  block_.resize(size_t(pes::HcaWave::kBlockFrames * wave_.channels));
  loops_ = stream->loop_ && (wave_.loop_end > 0 || stream->whole_);
  begin_ = loops_ ? wave_.loop_begin : 0;
  end_ = loops_ && wave_.loop_end ? wave_.loop_end : wave_.frames;
  lead_ = int64_t(wave_.rate) * stream->delay_ms_ / 1000;
  return true;
}

void PesSoundPlayback::_start(double from) {
  played_ = int64_t(from * wave_.rate), turns_ = 0;
  Jump(std::max<int64_t>(played_ - lead_, 0));
  playing_ = true;
  begin_resample();
}

void PesSoundPlayback::Jump(int64_t frame) {
  frame_ = frame;
  const int block = int((frame + wave_.delay) / pes::HcaWave::kBlockFrames);
  if (block > 0 && block <= wave_.blocks && held_ != block - 1) wave_.Block(block - 1, block_.data());
  held_ = -1;
}

bool PesSoundPlayback::Fill() {
  const int block = int((frame_ + wave_.delay) / pes::HcaWave::kBlockFrames);
  if (block == held_) return true;
  held_ = block;
  return block < wave_.blocks && wave_.Block(block, block_.data());
}

float PesSoundPlayback::Level() const {
  const float ms = float(double(played_) * 1000.0 / wave_.rate);
  float level = stream_->attack_ms_ > 0 ? std::clamp((ms - float(stream_->delay_ms_)) / float(stream_->attack_ms_), 0.0f, 1.0f) : 1.0f;
  for (const pes::SoundCurve& curve : stream_->envelopes_) level *= curve.At(ms - float(curve.start_ms));
  return level;
}

int32_t PesSoundPlayback::_mix_resampled(AudioFrame* out, int32_t frames) {
  constexpr int32_t kFadeStep = 64;  // the fades are straight in between
  // INF: PES's output is stereo here; the back pair joins the front one at the usual 3 dB less.
  constexpr float kBack = 0.70710678f;
  int32_t done = 0;
  while (playing_ && done < frames) {
    if (played_ < lead_) {
      out[done++] = {0, 0}, ++played_;
      continue;
    }
    if (frame_ >= end_) {
      if (!loops_) {
        playing_ = false;
        break;
      }
      ++turns_;
      Jump(begin_);
    }
    if (!Fill()) {
      playing_ = false;
      break;
    }
    const int64_t at = (frame_ + wave_.delay) % pes::HcaWave::kBlockFrames;
    const int32_t n = int32_t(std::min<int64_t>({kFadeStep, frames - done, pes::HcaWave::kBlockFrames - at, end_ - frame_}));
    const float from = Level();
    played_ += n;
    const float step = (Level() - from) / float(n);
    const float* in = &block_[size_t(at) * size_t(wave_.channels)];
    for (int32_t i = 0; i < n; ++i, in += wave_.channels) {
      const float level = from + step * float(i);
      float left = in[0], right = wave_.channels > 1 ? in[1] : in[0];
      if (wave_.channels == 4) left += kBack * in[2], right += kBack * in[3];
      out[done++] = {left * level, right * level};
    }
    frame_ += n;
  }
  for (int32_t i = done; i < frames; ++i) out[i] = {0, 0};
  return done;
}

}  // namespace godot
