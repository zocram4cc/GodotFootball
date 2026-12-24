#include "gdext/pes_audio.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

namespace godot {
namespace {

// The banks of the effects, the referee's whistle and the crowd, with the sibling archive of the one that streams.
struct BankFile { const char* acb; const char* awb; };
constexpr BankFile kBanks[] = {  // for a match whose sound PES does not run itself (MatchCues::own)
    {"common/sound/match/acb/SE_Movement.acb", nullptr},
    // ponytail: PES has a whistle pack per referee (A to F); the frame does not say which referee this is.
    {"common/sound/match/acb/referee/SE_Referee_A.acb", nullptr},
    {"common/sound/match/acb/cheers/SE_Cheers_CM_Anger.acb", nullptr},
    {"common/sound/match/acb/cheers/SE_Cheers_CM_Base.acb", "common/sound/match/awb/cheers/SE_Cheers_CM_Base.awb"},
    {"common/sound/match/acb/cheers/SE_Cheers_CM_Common.acb", "common/sound/match/awb/cheers/SE_Cheers_CM_Common.awb"},
    {"common/sound/match/acb/cheers/SE_Cheers_CM_Goal.acb", "common/sound/match/awb/cheers/SE_Cheers_CM_Goal.awb"},
    {"common/sound/match/acb/cheers/SE_Cheers_CM_Goal_OHH.acb", "common/sound/match/awb/cheers/SE_Cheers_CM_Goal_OHH.awb"},
    {"common/sound/match/acb/cheers/SE_Cheers_CM_Goal_YEAH.acb", "common/sound/match/awb/cheers/SE_Cheers_CM_Goal_YEAH.awb"},
    {"common/sound/match/acb/cheers/SE_Cheers_CM_Special_CK.acb", nullptr},
    {"common/sound/match/acb/cheers/SE_Cheers_CM_Special_CK_A.acb", nullptr},
    {"common/sound/match/acb/cheers/SE_Cheers_CM_Special_ETC_A.acb", nullptr},
    {"common/sound/match/acb/cheers/SE_Cheers_CM_Special_FK.acb", nullptr},
    {"common/sound/match/acb/cheers/SE_Cheers_CM_Special_FK_A.acb", nullptr},
    {"common/sound/match/acb/cheers/SE_Cheers_CM_Special_GK.acb", nullptr},
    {"common/sound/match/acb/cheers/SE_Cheers_CM_Special_GK_A.acb", nullptr},
    {"common/sound/match/acb/cheers/SE_Cheers_CM_Special_GK_B.acb", nullptr},
    {"common/sound/match/acb/cheers/SE_Cheers_CM_Special_GK_C.acb", nullptr},
    {"common/sound/match/acb/cheers/SE_Cheers_CM_Special_GK_D.acb", nullptr},
    {"common/sound/match/acb/cheers/SE_Cheers_CM_Special_Pass.acb", nullptr},
    {"common/sound/match/acb/cheers/SE_Cheers_CM_Special_Pass_A.acb", nullptr},
    {"common/sound/match/acb/cheers/SE_Cheers_CM_Surprise.acb", nullptr},
    {"common/sound/match/acb/cheers/SE_Cheers_CM_Surprise_WOO_A.acb", nullptr},
    {"common/sound/match/acb/cheers/SE_Cheers_CZ_Base.acb", "common/sound/match/awb/cheers/SE_Cheers_CZ_Base.awb"},
    {"common/sound/match/acb/cheers/SE_Cheers_CZ_Common.acb", "common/sound/match/awb/cheers/SE_Cheers_CZ_Common.awb"},
};
constexpr const char* kRules = "common/sound/config/Se/se_config.bin";
constexpr const char* kMixer = "common/sound/menu/PES2021.acf";
constexpr const char* kBed = "SE_AMBIENT_NORM";  // the crowd zone's ambience
constexpr int kReferee = 22, kObjectTouch = 14, kShoot = 5, kCatch = 8, kPunch = 9, kPost = 1, kCrossbar = 2;
// PES's numbers for what stopped play (MI+0x1574), the restarts and the judgements (src/pes/sound_rules.cpp).
constexpr int kStatusOut = 4, kStatusFoul = 5, kYellow = 3, kRed = 4;
constexpr int kKickOff = 1, kThrowIn = 2, kGoalKick = 3, kCornerKick = 4, kFreeKick = 5, kPenaltyKick = 6;
constexpr float kHalfLength_m = 52.5f, kGoalHalfWidth_m = 3.66f, kGoalHeight_m = 2.44f;

}  // namespace

Error PesAudio::load(const Ref<PesLibrary>& library) {
  ERR_FAIL_COND_V(library.is_null(), ERR_INVALID_PARAMETER);
  library_ = library;
  std::string error;
  auto read = [&](const char* path) { return library->vfs().Read(path, &error); };
  const auto config = read(kRules);
  if (!config || !rules_.Load(*config, &error)) {
    UtilityFunctions::push_error(String("PES's sounds: ") + String::utf8(error.c_str()));
    return ERR_FILE_CORRUPT;
  }
  for (const std::string& path : library->vfs().List("common/sound/"))
    if (path.ends_with(".acb")) paths_[path.substr(path.rfind('/') + 1, path.size() - path.rfind('/') - 5)] = path;
  for (size_t i = std::size(kBanks); i-- > 0;) OpenBank(kBanks[i].acb);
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
    auto waves = library_->vfs().Exists(awb) ? library_->vfs().Read(awb, &error) : std::optional<std::vector<uint8_t>>(std::in_place);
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

// The cue's streams; `volumes` gets each one's linear level on PES's mixer.
Array PesAudio::Waves(const std::string& cue, bool loop, PackedFloat32Array* volumes) {
  std::vector<Part> parts;
  Gather(cue, loop, 0, pes::SoundRoute(), 0, {}, &parts);
  Array out;
  for (const Part& part : parts) {
    out.push_back(part.stream);
    if (volumes) volumes->push_back(mix_.Gain(part.route));
  }
  return out;
}

// Adds one play of `cue`, taken `delay_ms` late along `outer`; a cue may hand on to a cue of another bank.
void PesAudio::Gather(const std::string& cue, bool loop, int delay_ms, const pes::SoundRoute& outer, int depth,
                      std::span<const std::string> labels, std::vector<Part>* out) {
  if (depth > 4) return;
  const size_t before = out->size();
  for (const size_t b : order_) {
    if (!banks_[b]->Has(cue)) continue;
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
        Gather(wave.link, loop, delay, route, depth + 1, labels, out);
        continue;
      }
      Ref<PesSoundStream> stream;
      stream.instantiate();
      stream->set(banks_[b], wave.hca, delay, loop, cue == kBed, route);
      out->push_back({stream, route});
    }
    if (out->size() != before) break;  // several banks name a cue; some only with silence
  }
}

Dictionary PesAudio::Sound(const std::string& cue, const Variant& position) {
  Dictionary d;
  d["cue"] = String(cue.c_str());
  d["position"] = position;
  PackedFloat32Array volumes;
  d["waves"] = Waves(cue, false, &volumes);
  d["volumes"] = volumes;
  return d;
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

Array PesAudio::events(const Ref<PesMatch>& match) {
  Array out;
  ERR_FAIL_COND_V(match.is_null(), out);
  const pes::MatchFrame& f = match->frame();
  FollowBanks(f.cues);
  for (uint32_t i = 0; i < f.cues.count; ++i) {
    const pes::MatchCue& cue = f.cues.cue[i];
    Dictionary d;
    d["handle"] = int64_t(cue.handle);
    d["fade_ms"] = cue.ms;
    if (cue.kind == pes::MatchCue::kStart) {
      std::vector<std::string> labels;
      for (const auto& label : cue.label)
        if (label[0]) labels.push_back(label);
      std::vector<Part> parts;
      Gather(cue.name, true, 0, pes::SoundRoute(), 0, labels, &parts);
      Running& sound = running_[cue.handle] = Running();
      Array waves;
      for (Part& part : parts) waves.push_back(part.stream), sound.routes.push_back(std::move(part.route));
      const std::string target = rules_.Target(cue.name);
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

// The crowd's reactions: the cues PES's supporter trees name (common/sound/config/Supporter/su_config.bin,
// docs/ports/pes-port-MatchAudio.md). APPROX: of each tree only the conditions this frame can answer are asked; where
// PES weighs a chance or a shot's result it reads from its sound listener (not run here), the tree's own fallback
// leaf (ConditionNone, "_GENE") is taken. The side fouled is taken to be the one that last had the ball.
void PesAudio::Crowd(const PesMatch& match, Array* out) {
  const pes::MatchFrame& f = match.frame();
  const pes::MatchSound& s = f.sound;
  const auto cheer = [&](int side, const char* what) {
    out->push_back(Sound(std::string(side ? "SE_A_" : "SE_H_") + what, Variant()));
  };
  for (uint32_t i = 0; i < s.touches; ++i) {
    const pes::SoundTouch& t = s.touch[i];
    if (t.kind == kObjectTouch) {
      if ((t.object == kPost || t.object == kCrossbar) && side_ >= 0) cheer(side_, "SF_HITBAR_02");
      continue;
    }
    if (kind_ == kShoot && t.keeper && t.side != side_ && side_ >= 0 && (t.kind == kCatch || t.kind == kPunch))
      cheer(side_, t.kind == kCatch ? "SF_SAVED_CATCH_GENE" : "SF_SAVED_PUNCH_05");
    if (t.kind == kShoot) shot_kmh_ = t.speed_kmh;
    side_ = t.side, kind_ = t.kind;
  }
  // PES records a change again while play stays stopped (the kick-off's placing): only a new status is the event.
  const bool changed = s.status_changed != 0 && s.status != status_;
  if (s.status_changed) status_ = s.status;
  if (const int scorer = match.goal_scorer(); scorer >= 0) cheer(scorer, side_ >= 0 && side_ != scorer ? "GL_OWN" : "GL_01");
  if (changed && s.status == kStatusOut && side_ >= 0) {
    const int other = 1 - side_;  // whose restart it is
    if (kind_ == kShoot && std::abs(f.ball[0]) > kHalfLength_m) {
      // SU_10_D: within 2 m of the goal's mouth and hard enough is near.
      const float dz = std::max(std::abs(f.ball[2]) - kGoalHalfWidth_m, 0.0f), dy = std::max(f.ball[1] - kGoalHeight_m, 0.0f);
      cheer(side_, std::hypot(dz, dy) <= 2.0f && shot_kmh_ >= 50.0f ? "SF_FAILED_NEAR_GENE" : "SF_FAILED_FAR_GENE");
    }
    if (s.restart == kCornerKick) cheer(other, "LO_GETCK_GENE");
    if (s.restart == kGoalKick && kind_ == kShoot) cheer(other, "LO_GETGK_GENE");
    if (s.restart == kThrowIn) cheer(other, "LO_SIDELINE_GENE");
  }
  if (changed && s.status == kStatusFoul && side_ >= 0) cheer(side_, "FL_JUDGE_GETFOUL_01");
  if (changed && s.status == kStatusFoul && (s.foul_judge == kYellow || s.foul_judge == kRed))
    for (int side = 0; side < 2; ++side) cheer(side, s.foul_judge == kRed ? "FL_CARD_RED" : "FL_CARD_YELLOW");
  if (s.restart_ready) {
    const int taker = side_ >= 0 ? 1 - side_ : 0;
    const int lead = std::abs(int(f.hud.score[0]) - int(f.hud.score[1]));
    if (s.restart == kKickOff)
      for (int side = 0; side < 2; ++side) cheer(side, "KICKOFF_RESTART");
    if (s.restart == kGoalKick) cheer(taker, lead == 0 ? "ST_GK_01" : "ST_GK_02");  // SU_14_A
    if (s.restart == kCornerKick) cheer(taker, "ST_CK_READY_GENE");                  // SU_13_A
    if (s.restart == kFreeKick) cheer(taker, lead <= 2 ? "ST_FK_01" : "ST_FK_GENE");  // SU_16_A
    if (s.restart == kPenaltyKick) cheer(taker, "ST_PK_01");                          // SU_15
  }
}

Array PesAudio::frame(const Ref<PesMatch>& match) {
  Array out;
  ERR_FAIL_COND_V(match.is_null(), out);
  const pes::MatchFrame& f = match->frame();
  const Vector3 ball(f.ball[0], f.ball[1], f.ball[2]);
  const float* referee = f.men[kReferee].position;
  const Vector3 whistle(referee[0], referee[1], referee[2]);
  for (const pes::SoundCue& cue : rules_.Frame(f.sound))
    out.push_back(Sound(cue.cue, cue.target == "SE_REFEREE_POS" ? whistle : ball));
  Crowd(**match, &out);
  return out;
}

Dictionary PesAudio::bed() {
  Dictionary d;
  PackedFloat32Array volumes;
  d["waves"] = Waves(kBed, true, &volumes);
  d["volumes"] = volumes;
  return d;
}

void PesAudio::_bind_methods() {
  ClassDB::bind_method(D_METHOD("load", "library"), &PesAudio::load);
  ClassDB::bind_method(D_METHOD("frame", "match"), &PesAudio::frame);
  ClassDB::bind_method(D_METHOD("events", "match"), &PesAudio::events);
  ClassDB::bind_method(D_METHOD("bed"), &PesAudio::bed);
}

}  // namespace godot
