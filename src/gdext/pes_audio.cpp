#include "gdext/pes_audio.hpp"

#include <cmath>
#include <cstring>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

namespace godot {
namespace {

// The banks of the effects, the referee's whistle and the crowd, with the sibling archive of the one that streams.
struct BankFile { const char* acb; const char* awb; };
constexpr BankFile kBanks[] = {
    {"common/sound/match/acb/SE_Movement.acb", nullptr},
    // ponytail: PES has a whistle pack per referee (A to F); the frame does not say which referee this is.
    {"common/sound/match/acb/referee/SE_Referee_A.acb", nullptr},
    {"common/sound/match/acb/cheers/SE_Cheers_CM_Goal.acb", "common/sound/match/awb/cheers/SE_Cheers_CM_Goal.awb"},
    {"common/sound/match/acb/cheers/SE_Cheers_CM_Surprise.acb", nullptr},
    {"common/sound/match/acb/cheers/SE_Cheers_CZ_Base.acb", nullptr},
};
constexpr const char* kRules = "common/sound/config/Se/se_config.bin";
constexpr const char* kBed = "SE_AMBIENT_NORM";  // the crowd zone's ambience
constexpr int kReferee = 22, kObjectTouch = 14, kShoot = 5, kCatch = 8, kPunch = 9, kPost = 1, kCrossbar = 2, kStatusGoal = 3;

}  // namespace

Error PesAudio::load(const Ref<PesLibrary>& library) {
  ERR_FAIL_COND_V(library.is_null(), ERR_INVALID_PARAMETER);
  std::string error;
  auto read = [&](const char* path) { return library->vfs().Read(path, &error); };
  const auto config = read(kRules);
  if (!config || !rules_.Load(*config, &error)) {
    UtilityFunctions::push_error(String("PES's sounds: ") + String::utf8(error.c_str()));
    return ERR_FILE_CORRUPT;
  }
  for (const BankFile& file : kBanks) {
    auto acb = read(file.acb);
    auto awb = file.awb ? read(file.awb) : std::optional<std::vector<uint8_t>>(std::in_place);
    pes::SoundBank bank;
    if (!acb || !awb || !bank.Open(std::move(*acb), std::move(*awb), &error)) {
      UtilityFunctions::push_error(String("PES's sounds: ") + file.acb + ": " + String::utf8(error.c_str()));
      return ERR_FILE_CORRUPT;
    }
    banks_.push_back(std::move(bank));
  }
  // The long crowd waves are decoded now, not at the goal they are for.
  for (const char* cue : {"SE_H_GL_01", "SE_A_GL_01"}) Waves(cue, false);
  return OK;
}

Array PesAudio::Waves(const std::string& cue, bool loop) {
  Array out;
  for (size_t b = 0; b < banks_.size(); ++b) {
    if (!banks_[b].Has(cue)) continue;
    for (const pes::SoundBank::Wave& wave : banks_[b].Cue(cue, picks_++)) {
      Ref<AudioStreamWAV>& stream = streams_[{b, wave.id, wave.delay_ms, loop}];
      if (stream.is_null()) {
        std::string error;
        const auto pcm = pes::DecodeHca(wave.hca, &error);
        if (!pcm) {
          UtilityFunctions::push_warning(String("PES's sounds: ") + cue.c_str() + ": " + error.c_str());
          continue;
        }
        const size_t lead = size_t(pcm->rate) * size_t(wave.delay_ms) / 1000 * size_t(pcm->channels);  // the cue's own delay, as silence
        PackedByteArray data;
        data.resize(int64_t((lead + pcm->samples.size()) * sizeof(int16_t)));
        data.fill(0);
        std::memcpy(data.ptrw() + lead * sizeof(int16_t), pcm->samples.data(), pcm->samples.size() * sizeof(int16_t));
        stream.instantiate();
        stream->set_format(AudioStreamWAV::FORMAT_16_BITS);
        stream->set_mix_rate(pcm->rate);
        stream->set_stereo(pcm->channels == 2);
        stream->set_data(data);
        if (loop) {
          stream->set_loop_mode(AudioStreamWAV::LOOP_FORWARD);
          stream->set_loop_begin(int(pcm->loop_end ? pcm->loop_begin : 0));
          stream->set_loop_end(int(pcm->loop_end ? pcm->loop_end : pcm->samples.size() / size_t(pcm->channels)));
        }
      }
      out.push_back(stream);
    }
    break;
  }
  return out;
}

Dictionary PesAudio::Sound(const std::string& cue, const Variant& position) {
  Dictionary d;
  d["cue"] = String(cue.c_str());
  d["position"] = position;
  d["waves"] = Waves(cue, false);
  return d;
}

// The crowd's reactions. PES's own choice is its supporter trees (su_config.bin), which are not decoded; these are the cues they name for the
// same events.
void PesAudio::Crowd(const pes::MatchFrame& f, Array* out) {
  const pes::MatchSound& s = f.sound;
  const char* const sides[] = {"SE_H_", "SE_A_"};
  auto cheer = [&](int side, const char* what) { out->push_back(Sound(std::string(sides[side]) + what, Variant())); };
  for (uint32_t i = 0; i < s.touches; ++i) {
    const pes::SoundTouch& t = s.touch[i];
    if (t.kind == kObjectTouch) {
      if ((t.object == kPost || t.object == kCrossbar) && side_ >= 0) cheer(side_, "SF_HITBAR_01");
      continue;
    }
    if (kind_ == kShoot && t.keeper && t.side != side_ && side_ >= 0 && (t.kind == kCatch || t.kind == kPunch))
      cheer(side_, t.kind == kCatch ? "SF_SAVED_CATCH_01" : "SF_SAVED_PUNCH_01");
    side_ = t.side, kind_ = t.kind;
  }
  if (s.status_changed && s.status == kStatusGoal) {
    // The side whose keeper is farther from the ball scored.
    const auto from_ball = [&](int man) { return std::hypot(f.men[man].position[0] - f.ball[0], f.men[man].position[2] - f.ball[2]); };
    const int scorer = from_ball(0) < from_ball(11) ? 1 : 0;
    cheer(scorer, side_ >= 0 && side_ != scorer ? "GL_OWN" : "GL_01");
  }
}

Array PesAudio::frame(const Ref<PesMatch>& match) {
  Array out;
  ERR_FAIL_COND_V(match.is_null(), out);
  const pes::MatchFrame& f = match->frame();
  const Vector3 ball(f.ball[0], f.ball[1], f.ball[2]);
  const float* referee = f.men[kReferee].position;
  for (const pes::SoundCue& cue : rules_.Frame(f.sound))
    out.push_back(Sound(cue.cue, cue.target == "SE_REFEREE_POS" ? Vector3(referee[0], referee[1], referee[2]) : ball));
  Crowd(f, &out);
  return out;
}

Array PesAudio::bed() { return Waves(kBed, true); }

void PesAudio::_bind_methods() {
  ClassDB::bind_method(D_METHOD("load", "library"), &PesAudio::load);
  ClassDB::bind_method(D_METHOD("frame", "match"), &PesAudio::frame);
  ClassDB::bind_method(D_METHOD("bed"), &PesAudio::bed);
}

}  // namespace godot
