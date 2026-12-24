#pragma once

#include <godot_cpp/variant/packed_float32_array.hpp>
#include <godot_cpp/classes/audio_stream_wav.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <map>
#include <tuple>
#include <vector>

#include "gdext/pes_library.hpp"
#include "gdext/pes_match.hpp"
#include "pes/sound_bank.hpp"
#include "pes/sound_rules.hpp"

namespace godot {

// PES's sounds for its match (docs/ports/pes-port-MatchAudio.md): its banks, its condition trees, and the waves they pick for a frame.
class PesAudio : public RefCounted {
  GDCLASS(PesAudio, RefCounted)

 public:
  Error load(const Ref<PesLibrary>& library);
  // What the match's newest frame sounds: an Array of {cue: String, position: Vector3 or null (the crowd), waves: [AudioStreamWAV]}.
  // Call once after every step: the sounds are the frame's events.
  Array frame(const Ref<PesMatch>& match);
  // The crowd that is always there: its waves loop.
  Dictionary bed();

 protected:
  static void _bind_methods();

 private:
  Array Waves(const std::string& cue, bool loop, PackedFloat32Array* volumes);
  void Gather(const std::string& cue, bool loop, int delay_ms, const pes::SoundRoute& outer, int depth, Array* out,
              PackedFloat32Array* volumes);
  Dictionary Sound(const std::string& cue, const Variant& position, bool loop = false);  // loop: the waves that loop do so
  void Crowd(const PesMatch& match, Array* out);
  // Opens the bank unless it is there already, and has its cues found before those of the banks opened earlier.
  void OpenBank(const std::string& acb);

  Ref<PesLibrary> library_;
  std::vector<pes::SoundBank> banks_;
  std::vector<std::string> files_;  // of each bank
  std::vector<size_t> order_;       // of the search, the bank opened last first
  pes::SoundRules rules_;
  std::map<std::tuple<size_t, uint32_t, int, bool>, Ref<AudioStreamWAV>> streams_;  // bank, wave, delay, loop
  pes::SoundMix mix_;
  uint32_t picks_ = 0;  // chooses among a cue's variants
  int side_ = -1, kind_ = 0;  // the last player's touch
  float shot_kmh_ = 0;        // of the last shot
  int status_ = 0;             // what last stopped play, 0 while it goes on
};

}  // namespace godot
