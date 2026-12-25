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
#include "pes/sound_places.hpp"

namespace godot {

// PES's sounds for its match (docs/ports/pes-port-MatchAudio.md): its banks.
class PesAudio : public RefCounted {
  GDCLASS(PesAudio, RefCounted)

 public:
  Error load(const Ref<PesLibrary>& library);
  // What PES's sound did since this was last asked, in order. {do: "start", handle, cue, position, waves, volumes,
  // fade_ms}, {do: "volume", handle, volumes, fade_ms}, {do: "stop", handle, fade_ms}.
  Array events(const Ref<PesMatch>& match);
  // A sound of PES's menus, by its bank ("SE_System") and cue: {cue, position: null, waves, volumes}.
  Dictionary menu_sound(const String& bank, const String& cue);
  // PES's list of the songs behind its menus, as the file has it (XML).
  PackedByteArray menu_playlist() const;
  // How loud the player wants a category of PES's mixer, 0 to 1. What runs already asks for its levels anew.
  void set_volume(const String& category, double level) { mix_.SetVolume(FromGd(category), float(level)); }
  PackedFloat32Array volumes(int64_t handle) const;

 protected:
  static void _bind_methods();

 private:
  struct Part { Ref<PesSoundStream> stream; pes::SoundRoute route; };
  void Gather(const std::string& cue, int delay_ms, const pes::SoundRoute& outer, int depth, std::span<const std::string> labels,
              std::vector<Part>* out);
  // One of PES's running sounds: how loud each of its waves is hangs on its controls.
  struct Running {
    std::vector<pes::SoundRoute> routes;
    std::unordered_map<uint32_t, float> controls;
    float volume = 1;
  };
  PackedFloat32Array Volumes(const Running& sound) const;
  void OpenBank(const std::string& acb);  // and has its cues found before those of the banks opened earlier
  void FollowBanks(const pes::MatchCues& cues);

  Ref<PesLibrary> library_;
  std::vector<std::shared_ptr<const pes::SoundBank>> banks_;
  std::vector<std::string> files_;  // of each bank
  std::vector<size_t> order_;       // of the search, the bank opened last first
  std::unordered_map<std::string, std::string> places_;  // of the cues that have one
  std::vector<std::string> open_;   // PES's open cue sheets as last seen
  std::unordered_map<std::string, std::string> paths_;  // "SE_Movement" -> its path in the game's files
  std::unordered_map<uint64_t, Running> running_;       // by PES's handle
  pes::SoundMix mix_;
  uint32_t picks_ = 0;  // chooses among a cue's variants
};

}  // namespace godot
