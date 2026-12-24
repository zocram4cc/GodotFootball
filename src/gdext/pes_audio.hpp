#pragma once

#include <godot_cpp/variant/packed_float32_array.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <map>
#include <span>
#include <string>
#include <tuple>
#include <unordered_map>
#include <vector>

#include "gdext/pes_library.hpp"
#include "gdext/pes_match.hpp"
#include "gdext/pes_sound_stream.hpp"
#include "pes/sound_bank.hpp"
#include "pes/sound_rules.hpp"

namespace godot {

// PES's sounds for its match (docs/ports/pes-port-MatchAudio.md): its banks, its condition trees, and the waves they pick for a frame.
class PesAudio : public RefCounted {
  GDCLASS(PesAudio, RefCounted)

 public:
  Error load(const Ref<PesLibrary>& library);
  // What the match's newest frame sounds: an Array of {cue: String, position: Vector3 or null (the crowd), waves: [PesSoundStream]}.
  // Call once after every step: the sounds are the frame's events.
  Array frame(const Ref<PesMatch>& match);
  // When PES runs its own sound (PesMatch.own_sound): what it did in the newest frame, in order. {do: "start", handle, cue, position, waves, volumes,
  // fade_ms}, {do: "volume", handle, volumes, fade_ms}, {do: "stop", handle, fade_ms}. Call once after every step.
  Array events(const Ref<PesMatch>& match);
  // The crowd that is always there: its waves loop.
  Dictionary bed();

 protected:
  static void _bind_methods();

 private:
  Array Waves(const std::string& cue, bool loop, PackedFloat32Array* volumes);
  struct Part { Ref<PesSoundStream> stream; pes::SoundRoute route; };
  void Gather(const std::string& cue, bool loop, int delay_ms, const pes::SoundRoute& outer, int depth, std::span<const std::string> labels,
              std::vector<Part>* out);
  // One of PES's running sounds: how loud each of its waves is hangs on its controls.
  struct Running {
    std::vector<pes::SoundRoute> routes;
    std::unordered_map<uint32_t, float> controls;
    float volume = 1;
  };
  PackedFloat32Array Volumes(const Running& sound) const;
  Dictionary Sound(const std::string& cue, const Variant& position);
  void Crowd(const PesMatch& match, Array* out);
  void OpenBank(const std::string& acb);  // and has its cues found before those of the banks opened earlier
  void FollowBanks(const pes::MatchCues& cues);

  Ref<PesLibrary> library_;
  std::vector<std::shared_ptr<const pes::SoundBank>> banks_;
  std::vector<std::string> files_;  // of each bank
  std::vector<size_t> order_;       // of the search, the bank opened last first
  pes::SoundRules rules_;
  std::vector<std::string> open_;   // PES's open cue sheets as last seen
  std::unordered_map<std::string, std::string> paths_;  // "SE_Movement" -> its path in the game's files
  std::unordered_map<uint64_t, Running> running_;       // by PES's handle
  pes::SoundMix mix_;
  uint32_t picks_ = 0;  // chooses among a cue's variants
  int side_ = -1, kind_ = 0;  // the last player's touch
  float shot_kmh_ = 0;        // of the last shot
  int status_ = 0;             // what last stopped play, 0 while it goes on
};

}  // namespace godot
