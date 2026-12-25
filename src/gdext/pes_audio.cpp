#include "gdext/pes_audio.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <utility>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

namespace godot {
namespace {

constexpr const char* kRules = "common/sound/config/Se/se_config.bin";
constexpr const char* kPlaylist = "common/sound/menu/playlist/Playlist.xml";
constexpr const char* kMixer = "common/sound/menu/PES2021.acf";
constexpr int kReferee = 22;  // among the frame's men

}  // namespace

Error PesAudio::load(const Ref<PesLibrary>& library) {
  ERR_FAIL_COND_V(library.is_null(), ERR_INVALID_PARAMETER);
  library_ = library;
  std::string error;
  auto read = [&](const char* path) { return library->vfs().Read(path, &error); };
  const auto config = read(kRules);
  auto places = config ? pes::ReadSoundPlaces(*config, &error) : std::nullopt;
  if (!places) {
    UtilityFunctions::push_error(String("PES's sounds: ") + String::utf8(error.c_str()));
    return ERR_FILE_CORRUPT;
  }
  places_ = std::move(*places);
  for (const std::string& path : library->vfs().List("common/sound/"))
    if (path.ends_with(".acb")) paths_[path.substr(path.rfind('/') + 1, path.size() - path.rfind('/') - 5)] = path;
  const auto acf = read(kMixer);
  if (!acf || !mix_.Open(*acf, &error)) {
    UtilityFunctions::push_error(String("PES's sounds: ") + String::utf8(error.c_str()));
    return ERR_FILE_CORRUPT;
  }
  return OK;
}

void PesAudio::OpenBank(const std::string& acb) {
  size_t b = size_t(std::find(files_.begin(), files_.end(), acb) - files_.begin());
  if (b == files_.size()) {
    std::string awb = acb;  // the archive of the waves it streams, if it has one: .../awb/NAME.awb beside .../acb/NAME.acb
    for (size_t at = 0; (at = awb.find("acb", at)) != std::string::npos; ++at) awb.replace(at, 3, "awb");
    std::string error;
    auto bytes = library_->vfs().Read(acb, &error);
    auto waves = library_->vfs().Exists(awb) ? library_->vfs().View(awb, &error) : std::optional<pes::FileView>(std::in_place);
    pes::SoundBank bank;
    if (!bytes || !waves || !bank.Open(std::move(*bytes), std::move(*waves), &error)) {
      // Some of an install's banks are empty; the cues of the others play.
      UtilityFunctions::push_warning(String("PES's sounds: ") + acb.c_str() + ": " + String::utf8(error.c_str()));
      return;
    }
    banks_.push_back(std::make_shared<const pes::SoundBank>(std::move(bank)));
    files_.push_back(acb);
  }
  std::erase(order_, b);
  order_.insert(order_.begin(), b);
}

// Adds one play of `cue`, taken `delay_ms` late along `outer`; a cue may hand on to a cue of another bank.
void PesAudio::Gather(const std::string& cue, int delay_ms, const pes::SoundRoute& outer, int depth,
                      std::span<const std::string> labels, std::vector<Part>* out) {
  if (depth > 4) return;
  const size_t before = out->size();
  for (const size_t b : order_) {
    if (!banks_[b]->Has(cue)) continue;
    const bool endless = !banks_[b]->LengthOf(cue).ms;
    for (const pes::SoundBank::Wave& wave : banks_[b]->Cue(cue, picks_++, labels)) {
      pes::SoundRoute route = wave.route;
      route.volume *= outer.volume;
      for (const uint32_t id : outer.categories)
        if (std::find(route.categories.begin(), route.categories.end(), id) == route.categories.end())
          route.categories.push_back(id);
      if (route.sends.empty()) route.sends = outer.sends;
      if (!route.release_ms) route.release_ms = outer.release_ms;
      if (!route.attack_ms) route.attack_ms = outer.attack_ms;
      for (pes::SoundCurve& curve : route.envelopes) curve.start_ms += delay_ms;
      route.controls.insert(route.controls.end(), outer.controls.begin(), outer.controls.end());
      route.envelopes.insert(route.envelopes.end(), outer.envelopes.begin(), outer.envelopes.end());
      const int delay = delay_ms + wave.delay_ms;
      if (!wave.link.empty()) {
        Gather(wave.link, delay, route, depth + 1, labels, out);
        continue;
      }
      Ref<PesSoundStream> stream;
      stream.instantiate();
      stream->set(banks_[b], wave.hca, delay, endless, route);
      out->push_back({stream, route});
    }
    if (out->size() != before) break;  // several banks name a cue; some only with silence
  }
}

// PES's open cue sheets, in the order PES looks a cue up in them.
void PesAudio::FollowBanks(const pes::MatchCues& cues) {
  std::vector<std::string> now(cues.bank, cues.bank + cues.banks);
  if (now == open_) return;
  open_ = std::move(now);
  order_.clear();
  for (auto name = open_.rbegin(); name != open_.rend(); ++name)
    if (const auto path = paths_.find(*name); path != paths_.end()) OpenBank(path->second);
}

PackedFloat32Array PesAudio::Volumes(const Running& sound) const {
  PackedFloat32Array out;
  for (const pes::SoundRoute& route : sound.routes) out.push_back(sound.volume * mix_.Gain(route, sound.controls));
  return out;
}

PackedFloat32Array PesAudio::volumes(int64_t handle) const {
  const auto sound = running_.find(uint64_t(handle));
  return sound == running_.end() ? PackedFloat32Array() : Volumes(sound->second);
}

Array PesAudio::events(const Ref<PesMatch>& match) {
  Array out;
  ERR_FAIL_COND_V(match.is_null(), out);
  const pes::MatchFrame& f = match->frame();
  FollowBanks(f.cues);
  for (const pes::MatchCue& cue : match->take_cues()) {
    Dictionary d;
    d["handle"] = int64_t(cue.handle);
    d["fade_ms"] = cue.ms;
    if (cue.kind == pes::MatchCue::kStart) {
      std::vector<std::string> labels;
      for (const auto& label : cue.label)
        if (label[0]) labels.push_back(label);
      std::vector<Part> parts;
      Gather(cue.name, 0, pes::SoundRoute(), 0, labels, &parts);
      Running& sound = running_[cue.handle] = Running();
      Array waves;
      for (Part& part : parts) waves.push_back(part.stream), sound.routes.push_back(std::move(part.route));
      const auto place = places_.find(cue.name);
      const std::string target = place == places_.end() ? std::string() : place->second;
      const float* referee = f.men[kReferee].position;
      d["do"] = "start";
      d["cue"] = String(cue.name);
      d["position"] = target.empty()               ? Variant()
                      : target == "SE_REFEREE_POS" ? Variant(Vector3(referee[0], referee[1], referee[2]))
                                                   : Variant(Vector3(f.ball[0], f.ball[1], f.ball[2]));
      d["waves"] = waves;
      d["volumes"] = Volumes(sound);
    } else {
      const auto found = running_.find(cue.handle);
      if (found == running_.end()) continue;
      Running& sound = found->second;
      if (cue.kind == pes::MatchCue::kStop) {
        int release = 0;
        for (const pes::SoundRoute& route : sound.routes) release = std::max(release, route.release_ms);
        d["do"] = "stop";
        d["fade_ms"] = cue.ms < 0 ? 0 : cue.ms > 0 ? cue.ms : release;
        running_.erase(found);
      } else {
        if (cue.kind == pes::MatchCue::kVolume) sound.volume = cue.value;
        else sound.controls[mix_.ControlId(cue.name)] = cue.value;
        d["do"] = "volume";
        d["volumes"] = Volumes(sound);
      }
    }
    out.push_back(d);
  }
  return out;
}

Dictionary PesAudio::menu_sound(const String& bank, const String& cue) {
  Dictionary d;
  const auto path = paths_.find(FromGd(bank));
  if (path == paths_.end()) return d;
  const std::vector<size_t> match_order = std::exchange(order_, {});  // the match looks only in the banks it opened
  OpenBank(path->second);
  std::vector<Part> parts;
  Gather(FromGd(cue), 0, pes::SoundRoute(), 0, {}, &parts);
  order_ = match_order;
  Running sound;
  Array waves;
  for (Part& part : parts) waves.push_back(part.stream), sound.routes.push_back(std::move(part.route));
  d["cue"] = cue;
  d["position"] = Variant();
  d["waves"] = waves;
  d["volumes"] = Volumes(sound);
  return d;
}

PackedByteArray PesAudio::menu_playlist() const {
  PackedByteArray bytes;
  if (library_.is_null()) return bytes;
  std::string why;
  if (const auto file = library_->vfs().Read(kPlaylist, &why)) {
    bytes.resize(int64_t(file->size()));
    std::memcpy(bytes.ptrw(), file->data(), file->size());
  }
  return bytes;
}

void PesAudio::_bind_methods() {
  ClassDB::bind_method(D_METHOD("menu_sound", "bank", "cue"), &PesAudio::menu_sound);
  ClassDB::bind_method(D_METHOD("menu_playlist"), &PesAudio::menu_playlist);
  ClassDB::bind_method(D_METHOD("set_volume", "category", "level"), &PesAudio::set_volume);
  ClassDB::bind_method(D_METHOD("volumes", "handle"), &PesAudio::volumes);
  ClassDB::bind_method(D_METHOD("load", "library"), &PesAudio::load);
  ClassDB::bind_method(D_METHOD("events", "match"), &PesAudio::events);
}

}  // namespace godot
