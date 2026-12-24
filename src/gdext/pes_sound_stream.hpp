#pragma once

#include <godot_cpp/classes/audio_frame.hpp>
#include <godot_cpp/classes/audio_stream.hpp>
#include <godot_cpp/classes/audio_stream_playback_resampled.hpp>
#include <memory>
#include <span>

#include "pes/sound_bank.hpp"

namespace godot {

// One wave of PES's sounds with the cue's own delay, fades and loop, decoded while it plays. A wave that has a loop plays it until it is stopped.
class PesSoundStream : public AudioStream {
  GDCLASS(PesSoundStream, AudioStream)

 public:
  // endless: the cue is; a wave of it without a loop of its own begins again when it ends.
  void set(std::shared_ptr<const pes::SoundBank> bank, std::span<const uint8_t> hca, int delay_ms, bool endless, const pes::SoundRoute& route);
  Ref<AudioStreamPlayback> _instantiate_playback() const override;

 protected:
  static void _bind_methods() {}

 private:
  friend class PesSoundPlayback;
  std::shared_ptr<const pes::SoundBank> bank_;  // holds the bytes
  std::span<const uint8_t> hca_;
  int delay_ms_ = 0, attack_ms_ = 0;
  bool endless_ = false;
  std::vector<pes::SoundCurve> envelopes_;
};

class PesSoundPlayback : public AudioStreamPlaybackResampled {
  GDCLASS(PesSoundPlayback, AudioStreamPlaybackResampled)

 public:
  bool open(const Ref<PesSoundStream>& stream);
  void _start(double from) override;
  void _stop() override { playing_ = false; }
  bool _is_playing() const override { return playing_; }
  int32_t _get_loop_count() const override { return turns_; }
  double _get_playback_position() const override { return double(played_) / wave_.rate; }
  int32_t _mix_resampled(AudioFrame* out, int32_t frames) override;
  float _get_stream_sampling_rate() const override { return float(wave_.rate); }

 protected:
  static void _bind_methods() {}

 private:
  void Jump(int64_t frame);
  bool Fill();            // the block that holds frame_
  float Level() const;    // of the cue's fades, now

  Ref<PesSoundStream> stream_;
  pes::HcaWave wave_;
  std::vector<float> block_;
  int held_ = -1;         // the block in block_
  int64_t frame_ = 0, begin_ = 0, end_ = 0;  // next frame of the wave; where it turns back to, and where it ends or does so
  int64_t played_ = 0, lead_ = 0;            // frames since the cue began; silence before the wave
  int turns_ = 0;
  bool playing_ = false, loops_ = false;
};

}  // namespace godot
