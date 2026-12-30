#include "gdext/pes_match.hpp"

#include <cmath>


#include <algorithm>
#include <cstring>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include "build_commit.h"
#include "gdext/pes_build.hpp"
#include "pes/afp.hpp"
#include "pes/shown_clock.hpp"
#include "rig/clip_pose.hpp"


namespace godot {
namespace {

constexpr uint32_t kKitIndexMask = 0x7F, kKitKeeperBit = 0x80;  // PES's kit id (FUN_141ea2400)

// The uniform slot of a player: each side's first man is its keeper.
int UniformSlot(int player) {
  constexpr int SIDE = pes::kMatchPlayers / 2;
  return player / SIDE * 2 + (player % SIDE == 0);
}
bool IsPlayer(int index) { return index >= 0 && index < pes::kMatchPlayers; }

constexpr float kJump_m = 2.0f;  // further than anything moves in 1/54 s (a shot of 60 m/s: 1.1 m): a restart placed it

Vector3 V(const float* p) { return Vector3(p[0], p[1], p[2]); }
Vector3 V(const pesrig::Vec3& p) { return Vector3(p.x, p.y, p.z); }
Quaternion Q(const pesrig::Quat& q) { return Quaternion(q.x, q.y, q.z, q.w); }
Quaternion Q(const float* q) { return Quaternion(q[0], q[1], q[2], q[3]); }

}  // namespace

void PesMatch::_bind_methods() {
  ClassDB::bind_method(D_METHOD("start", "library", "program", "state", "image", "options"), &PesMatch::start, DEFVAL(PackedStringArray()));
  ClassDB::bind_method(D_METHOD("step"), &PesMatch::step);
  ClassDB::bind_method(D_METHOD("frame_number"), &PesMatch::frame_number);
  ClassDB::bind_method(D_METHOD("man_count"), &PesMatch::man_count);
  ClassDB::bind_method(D_METHOD("man_present", "index"), &PesMatch::man_present);
  ClassDB::bind_method(D_METHOD("referee_props"), &PesMatch::referee_props);
  ClassDB::bind_method(D_METHOD("man_id", "index"), &PesMatch::man_id);
  ClassDB::bind_method(D_METHOD("man_position", "index", "alpha"), &PesMatch::man_position);
  ClassDB::bind_method(D_METHOD("man_heading", "index", "alpha"), &PesMatch::man_heading);
  ClassDB::bind_method(D_METHOD("pose", "index", "skeleton", "alpha"), &PesMatch::pose);
  ClassDB::bind_method(D_METHOD("rest_hands", "skeleton", "holds_flag"), &PesMatch::rest_hands, DEFVAL(false));
  ClassDB::bind_method(D_METHOD("man_kit", "index"), &PesMatch::man_kit);
  ClassDB::bind_method(D_METHOD("man_keeper", "index"), &PesMatch::man_keeper);
  ClassDB::bind_method(D_METHOD("man_captain", "index"), &PesMatch::man_captain);
  ClassDB::bind_method(D_METHOD("man_number", "index"), &PesMatch::man_number);
  ClassDB::bind_method(D_METHOD("stadium"), &PesMatch::stadium);
  ClassDB::bind_method(D_METHOD("ball_id"), &PesMatch::ball_id);
  ClassDB::bind_method(D_METHOD("night"), &PesMatch::night);
  ClassDB::bind_method(D_METHOD("weather"), &PesMatch::weather);
  ClassDB::bind_method(D_METHOD("season"), &PesMatch::season);
  ClassDB::bind_method(D_METHOD("over"), &PesMatch::over);
  ClassDB::bind_method(D_METHOD("at_break"), &PesMatch::at_break);
  ClassDB::bind_method(D_METHOD("report"), &PesMatch::report);
  ClassDB::bind_method(D_METHOD("records"), &PesMatch::records);
  ClassDB::bind_method(D_METHOD("man_name", "index"), &PesMatch::man_name);
  ClassDB::bind_method(D_METHOD("man_look", "index"), &PesMatch::man_look);
  ClassDB::bind_method(D_METHOD("official_kit"), &PesMatch::official_kit);
  ClassDB::bind_method(D_METHOD("banner_teams"), &PesMatch::banner_teams);
  ClassDB::bind_method(D_METHOD("banner_slogans"), &PesMatch::banner_slogans);
  ClassDB::bind_method(D_METHOD("banner_colours"), &PesMatch::banner_colours);
  ClassDB::bind_method(D_METHOD("ball_position", "alpha"), &PesMatch::ball_position);
  ClassDB::bind_method(D_METHOD("ball_rotation", "alpha"), &PesMatch::ball_rotation);
  ClassDB::bind_method(D_METHOD("ball_shown"), &PesMatch::ball_shown);
  ClassDB::bind_method(D_METHOD("scene_balls", "alpha"), &PesMatch::scene_balls);
  ClassDB::bind_method(D_METHOD("take_opened_cuts"), &PesMatch::take_opened_cuts);
  ClassDB::bind_method(D_METHOD("shape_net", "mesh", "net", "alpha"), &PesMatch::shape_net);
  ClassDB::bind_method(D_METHOD("ball_known"), &PesMatch::ball_known);
  ClassDB::bind_method(D_METHOD("hud"), &PesMatch::hud);
  ClassDB::bind_method(D_METHOD("tag_place", "side", "alpha"), &PesMatch::tag_place);
  ClassDB::bind_method(D_METHOD("marker_place", "marker", "alpha"), &PesMatch::marker_place);
  ClassDB::bind_method(D_METHOD("marker_colours"), &PesMatch::marker_colours);
  ClassDB::bind_method(D_METHOD("popups"), &PesMatch::popups);
  ClassDB::bind_method(D_METHOD("order", "text"), &PesMatch::order);
  ClassDB::bind_method(D_METHOD("frame_waits"), &PesMatch::frame_waits);
  ClassDB::bind_method(D_METHOD("coach"), &PesMatch::coach);
  ClassDB::bind_static_method("PesMatch", D_METHOD("plans", "program", "arguments"), &PesMatch::plans);
  ClassDB::bind_method(D_METHOD("debug"), &PesMatch::debug);
  ClassDB::bind_method(D_METHOD("place_camera", "camera", "alpha"), &PesMatch::place_camera);
  ClassDB::bind_method(D_METHOD("kept_picture"), &PesMatch::kept_picture);
  ClassDB::bind_method(D_METHOD("moved_objects", "alpha"), &PesMatch::moved_objects);
  ClassDB::bind_method(D_METHOD("pose_scene_object", "index", "skeleton", "alpha"), &PesMatch::pose_scene_object);
  ClassDB::bind_method(D_METHOD("scene_objects", "alpha"), &PesMatch::scene_objects);
  ClassDB::bind_method(D_METHOD("stadium_shown"), &PesMatch::stadium_shown);
  ClassDB::bind_method(D_METHOD("play_camera"), &PesMatch::play_camera);
  ClassDB::bind_method(D_METHOD("replays"), &PesMatch::replays);
  ClassDB::bind_method(D_METHOD("scene_exposure"), &PesMatch::scene_exposure);
  ClassDB::bind_method(D_METHOD("stands"), &PesMatch::stands);
  ClassDB::bind_method(D_METHOD("screens"), &PesMatch::screens);
  ClassDB::bind_method(D_METHOD("stand_shown", "stand"), &PesMatch::stand_shown);
  ClassDB::bind_method(D_METHOD("hidden_stands_cast"), &PesMatch::hidden_stands_cast);
  ClassDB::bind_method(D_METHOD("scene_hidden"), &PesMatch::scene_hidden);
}

Error PesMatch::start(const Ref<PesLibrary>& library, const String& program, const String& state, const String& image,
                      const PackedStringArray& options) {
  program_.Stop();
  if (library.is_null() || !library->rig()) {
    UtilityFunctions::push_error("PesMatch: library is not open");
    return ERR_UNCONFIGURED;
  }
  library_ = library;
  std::vector<std::string> argv = {FromGd(program), FromGd(state), FromGd(image), library->vfs().Root()};
  for (const String& o : options) argv.push_back(FromGd(o));
  constexpr size_t kFramesAhead = 2;  // lets the program work ahead while pictures are drawn
  if (const std::string trouble = program_.Start(argv, kFramesAhead * sizeof(pes::MatchFrame)); !trouble.empty()) {
    UtilityFunctions::push_error("PesMatch: cannot run ", program, ": ", trouble.c_str());
    return ERR_CANT_FORK;
  }
  now_ = before_ = {};
  got_ = 0;
  soundCues_.clear();  // of the program before this one, not yet heard
  cuts_.clear();
  return OK;
}

Error PesMatch::step() {
  if (!program_.Runs()) return ERR_UNCONFIGURED;
  TakeFrame(true);
  if (got_ < sizeof next_) {
    program_.Stop();
    return ERR_FILE_EOF;
  }
  got_ = 0;
  before_ = now_;
  posesBefore_ = posesNow_;
  fingersBefore_ = fingersNow_;
  const pes::MatchFrame& next = next_;
  if (next.magic != pes::kMatchFrameMagic) {
    UtilityFunctions::push_error("PesMatch: the program writes another frame format; build both together");
    program_.Stop();
    return ERR_FILE_UNRECOGNIZED;
  }
  const bool first = now_.magic != pes::kMatchFrameMagic;
  now_ = next;
  soundCues_.insert(soundCues_.end(), now_.cues.cue, now_.cues.cue + now_.cues.count);
  for (uint32_t i = 0; i < now_.cuts.count; ++i) cuts_.push_back(String::utf8(now_.cuts.file[i]));
  for (int i = 0; i < pes::kMatchMen; ++i) {
    if (!now_.men[i].present) continue;
    posesNow_[size_t(i)] = pesrig::LocalPoseOf(*library_->rig(), now_.men[i]);
    if (!now_.hands.known[i]) continue;
    for (const bool right : {false, true}) fingersNow_[size_t(i)][right] = pesrig::LocalFingersOf(*library_->rig(), now_.hands.finger[i][right], right);
  }
  if (first) {  // nothing to come from yet
    before_ = now_;
    posesBefore_ = posesNow_;
    fingersBefore_ = fingersNow_;
  }
  return OK;
}

bool PesMatch::frame_waits() { return program_.Runs() && TakeFrame(false); }

// The rest of the frame coming in, as far as it is there or, with `wait`, all of it. True when step() has something to do: a frame, or a program that is gone.
bool PesMatch::TakeFrame(bool wait) {
  while (got_ < sizeof next_) {
    size_t n = 0;
    switch (program_.Read(reinterpret_cast<char*>(&next_) + got_, sizeof next_ - got_, wait, &n)) {
      case os::Child::Got::kBytes: got_ += n; break;
      case os::Child::Got::kNothingYet: return false;
      case os::Child::Got::kGone: return true;
    }
  }
  return true;
}

void PesMatch::order(const String& text) {
  if (program_.Runs() && !program_.Write(FromGd(text) + '\n')) UtilityFunctions::push_warning("PesMatch: the order was not taken: ", text);
}

namespace {

template <class T>
PackedByteArray Bytes(const T& from) {
  PackedByteArray to;
  for (const uint8_t b : from) to.append(b);
  return to;
}

Dictionary DetailsOf(const pes::CoachDetails& d) {
  Dictionary of;
  of["age"] = d.age;
  of["height"] = d.height_cm;
  of["weight"] = d.weight_kg;
  of["left_footed"] = d.left_footed != 0;
  of["playing_style"] = d.playing_style;
  of["inspire"] = Bytes(d.inspire);
  of["ability"] = Bytes(d.ability);
  of["skills"] = int64_t(d.skills);
  of["com_styles"] = d.com_styles;
  return of;
}

Dictionary ManOf(const pes::CoachMan& m) {
  Dictionary man;
  man["id"] = m.id;
  man["shirt"] = m.shirt;
  man["name"] = String::utf8(pes::afp::Plain(m.name).c_str());
  man["shown_name"] = String::utf8(m.name);  // with the colour a team gave it, which PES's letters take from the text
  man["position"] = m.position;
  man["own_position"] = m.own_position == pes::kNotKnown ? -1 : m.own_position;
  man["condition"] = m.condition == pes::kNotKnown ? -1 : m.condition;
  man["rating"] = Bytes(m.rating);
  man["aptitude"] = Bytes(m.aptitude);
  man["figure"] = Bytes(m.figure);
  man["duty"] = Bytes(m.duty);
  man["details"] = DetailsOf(m.details);
  man["stamina"] = m.stamina;
  man["may_play"] = m.may_play != 0;
  man["yellow"] = m.yellow;
  man["red"] = m.red;
  man["hurt"] = m.hurt;
  man["came_on"] = m.came_on != 0;
  man["went_off"] = m.went_off != 0;
  return man;
}

Dictionary FormationOf(const pes::CoachFormation& f) {
  Dictionary phase;
  phase["position"] = Bytes(f.position);
  phase["depth"] = Bytes(f.depth);
  phase["width"] = Bytes(f.width);
  return phase;
}

Dictionary PresetOf(const pes::CoachPreset& p) {
  Array phases;
  for (const pes::CoachFormation& f : p.phase) phases.append(FormationOf(f));
  Dictionary preset;
  preset["phases"] = phases;
  preset["fluid"] = p.fluid != 0;
  preset["marks"] = Bytes(p.mark);
  preset["sliders"] = Bytes(p.slider);
  preset["styles"] = Bytes(p.style);
  preset["instructions"] = Bytes(p.instruction);
  preset["instructions_on"] = Bytes(p.instruction_on);
  preset["instruction_men"] = Bytes(p.instruction_man);
  return preset;
}

Array PlansOf(const pes::MatchCoach (&of)[2]) {
  Array sides;
  for (const pes::MatchCoach& c : of) {
    Array men, waiting, presets;
    for (int i = 0; i < std::min<int>(c.men, pes::kSquadMen); ++i) men.append(ManOf(c.man[i]));
    for (int i = 0; i < std::min<int>(c.waiting, pes::kChangesWaiting); ++i) waiting.append(Vector2i(c.off[i], c.on[i]));
    for (const pes::CoachPreset& p : c.preset) presets.append(PresetOf(p));
    Dictionary side;
    side["men"] = men;
    side["waiting"] = waiting;
    side["presets"] = presets;
    side["plan"] = c.plan;
    side["instructions"] = Bytes(c.instruction);
    side["instructions_on"] = Bytes(c.instruction_on);
    side["sliders"] = Bytes(c.slider);
    side["styles"] = Bytes(c.style);
    side["captain"] = c.captain;
    side["takers"] = Bytes(c.taker);
    side["joiners"] = Bytes(c.joiner);
    side["changes_left"] = c.changes_left;
    side["changes_allowed"] = c.changes_allowed;
    side["changes_used"] = c.changes_used;
    side["freehand"] = c.freehand != 0;
    side["auto_changes"] = c.auto_changes;
    side["auto_level"] = c.auto_level != 0;
    side["auto_preset"] = c.auto_preset != 0;
    side["auto_trap"] = c.auto_trap != 0;
    side["auto_switch"] = c.pad_preset != 0;
    side["lineup"] = c.lineup;
    side["place_of"] = Bytes(c.place_of);
    Array standard;
    for (const pes::CoachFormation& f : c.standard) standard.append(FormationOf(f));
    side["standard"] = standard;
    sides.append(side);
  }
  return sides;
}

}  // namespace

Array PesMatch::records() const {
  Array out;
  for (int side = 0; side < 2; ++side) {
    Array men;
    for (int i = 0; i < std::min<int>(now_.report.men[side], pes::kRecordMen); ++i) {
      const pes::ManRecord& r = now_.report.man[side][i];
      PackedInt32Array value, of;
      for (int row = 0; row < pes::kRecordRows; ++row) value.append(r.value[row]), of.append(r.of[row]);
      Dictionary man;
      man["name"] = String::utf8(r.name);  // with the colour a team gave it
      man["shirt"] = r.shirt;
      man["position"] = r.position;
      man["man_of_the_match"] = r.man_of_the_match != 0;
      man["keeper"] = r.keeper != 0;
      man["minutes"] = r.minutes;
      man["value"] = value;
      man["of"] = of;
      man["rating"] = r.rating;
      man["dribbled_m"] = r.dribbled_m;
      man["speed_kmh"] = r.speed_kmh;
      man["area"] = Bytes(r.area);
      men.append(man);
    }
    out.append(men);
  }
  return out;
}

Dictionary PesMatch::report() const {
  const pes::MatchReport& r = now_.report;
  Array counts, events;
  for (const auto& side : r.count) {
    PackedInt32Array row;
    for (const uint16_t n : side) row.append(n);
    counts.append(row);
  }
  for (int i = 0; i < std::min<int>(r.events, pes::kMatchEvents); ++i) {
    const pes::MatchEvent& e = r.event[i];
    Dictionary event;
    event["kind"] = int(e.kind);
    event["side"] = e.side;
    event["period"] = e.period;
    event["minute"] = e.minute;
    event["added"] = e.added;
    event["own_goal"] = e.own_goal != 0;
    event["red"] = e.red != 0;
    event["name"] = String::utf8(pes::afp::Plain(e.name).c_str());
    event["other"] = String::utf8(pes::afp::Plain(e.other).c_str());
    events.append(event);
  }
  Dictionary out;
  out["possession"] = Vector2i(r.possession[0], r.possession[1]);
  out["counts"] = counts;
  out["shoot_out"] = r.shoot_out ? Array::make(r.shoot_out_goals[0], r.shoot_out_goals[1]) : Array();
  out["events"] = events;
  Array attack, won;
  for (int side = 0; side < 2; ++side) {
    attack.append(Bytes(r.attack[side]));
    PackedVector2Array places;
    for (int i = 0; i < std::min<int>(r.wins[side], pes::kWins); ++i) places.append(Vector2(r.won[side][i].along, r.won[side][i].across));
    won.append(places);
  }
  out["attack"] = attack;
  out["won"] = won;
  return out;
}

Array PesMatch::coach() const { return PlansOf(now_.coach); }

Array PesMatch::plans(const String& program, const PackedStringArray& arguments) {
  std::vector<std::string> argv = {FromGd(program)};
  for (const String& word : arguments) argv.push_back(FromGd(word));
  pes::MatchCoach sides[2];
  os::Child teller;
  if (!teller.Start(argv, sizeof sides).empty()) return Array();
  size_t got = 0;
  for (size_t n = 0; got < sizeof sides && teller.Read(reinterpret_cast<char*>(sides) + got, sizeof sides - got, true, &n) == os::Child::Got::kBytes;) got += n;
  return got == sizeof sides ? PlansOf(sides) : Array();
}

bool PesMatch::Continuous(int index) const {
  const pes::MatchMan &a = before_.men[index], &b = now_.men[index];
  return a.present && a.id == b.id && V(a.position).distance_squared_to(V(b.position)) < kJump_m * kJump_m;
}

bool PesMatch::man_present(int index) const { return Known(index) && now_.men[index].present; }
int PesMatch::man_id(int index) const { return Known(index) ? int(now_.men[index].id) : 0; }

int PesMatch::man_kit(int index) const { return IsPlayer(index) ? int(now_.people.kit[UniformSlot(index)] & kKitIndexMask) : 0; }
bool PesMatch::man_keeper(int index) const { return IsPlayer(index) && now_.people.kit[UniformSlot(index)] & kKitKeeperBit; }
int PesMatch::man_number(int index) const { return IsPlayer(index) ? int(now_.people.number[index]) : 0; }
bool PesMatch::man_captain(int index) const {
  if (!IsPlayer(index)) return false;
  const pes::MatchCoach& side = now_.coach[index / pes::kOnPitch];
  return side.captain < pes::kSquadMen && side.man[side.captain].id == now_.men[index].id;
}
PackedColorArray PesMatch::banner_colours() const {
  PackedColorArray colours;
  for (const auto& side : now_.people.banner_colour)
    for (const auto& c : side) colours.push_back(Color(c[0] / 255.0f, c[1] / 255.0f, c[2] / 255.0f));
  return colours;
}
String PesMatch::man_name(int index) const { return IsPlayer(index) ? String::utf8(now_.people.name[index]) : String(); }
PackedByteArray PesMatch::man_look(int index) const {
  PackedByteArray look;
  if (!IsPlayer(index)) return look;
  look.resize(pes::kLookBytes);
  std::memcpy(look.ptrw(), now_.people.look[index], pes::kLookBytes);
  return look;
}

Vector3 PesMatch::man_position(int index, double alpha) const {
  if (!Known(index)) return Vector3();
  const Vector3 to = V(now_.men[index].position);
  return Continuous(index) ? V(before_.men[index].position).lerp(to, real_t(alpha)) : to;
}

double PesMatch::man_heading(int index, double alpha) const {
  if (!Known(index)) return 0.0;
  const double to = now_.men[index].heading_rad;
  return Continuous(index) ? Math::lerp_angle(double(before_.men[index].heading_rad), to, alpha) : to;
}

// Once for a character, and again when PES says otherwise of the man.
void PesMatch::GiveBuild(int index, Skeleton3D* skeleton) const {
  const pes::MatchMan& man = now_.men[index];
  Built& built = built_[size_t(index)];
  if (man.size <= 0 || (built.skeleton == skeleton->get_instance_id() && built.size == man.size && !std::memcmp(built.stretch, man.stretch, sizeof man.stretch))) return;
  BuildMan(skeleton, *library_->rig(), man);
  built.skeleton = skeleton->get_instance_id();
  built.size = man.size;
  std::memcpy(built.stretch, man.stretch, sizeof man.stretch);
}

void PesMatch::pose(int index, Skeleton3D* skeleton, double alpha) const {
  if (!man_present(index) || !skeleton || skeleton->get_bone_count() < pes::kMatchJoints) return;
  GiveBuild(index, skeleton);
  const pesrig::LocalPose& to = posesNow_[size_t(index)];
  const pesrig::LocalPose& from = Continuous(index) ? posesBefore_[size_t(index)] : to;
  for (int j = 0; j < pes::kMatchJoints; ++j) {
    skeleton->set_bone_pose_position(j, V(from.position[size_t(j)]).lerp(V(to.position[size_t(j)]), real_t(alpha)));
    skeleton->set_bone_pose_rotation(j, Q(from.rotation[size_t(j)]).slerp(Q(to.rotation[size_t(j)]), real_t(alpha)));
  }
  if (!now_.hands.known[index] || skeleton->get_bone_count() < pes::kMatchJoints + 2 * pes::kFingerJoints) return;
  const auto& fingers = fingersNow_[size_t(index)];
  const auto& earlier = Continuous(index) && before_.hands.known[index] ? fingersBefore_[size_t(index)] : fingers;
  for (int side = 0; side < 2; ++side)
    for (int j = 0; j < pes::kFingerJoints; ++j)
      skeleton->set_bone_pose_rotation(pes::kMatchJoints + side * pes::kFingerJoints + j,
                                       Q(earlier[size_t(side)][size_t(j)]).slerp(Q(fingers[size_t(side)][size_t(j)]), real_t(alpha)));
}

void PesMatch::rest_hands(Skeleton3D* skeleton, bool holds_flag) const {
  if (!skeleton || library_.is_null() || !library_->hand_sequences() || !library_->hand_poses()) return;
  static constexpr const char* DEFAULT_HAND_POSE = "normal3";  // the engine's track default (FUN_141eb6840)
  const auto& names = library_->hand_sequences()->poses;
  static constexpr const char* FLAG_HAND_POSE = "hatanigiri";  // an assistant's left hand in the live game (pes-re-animselect.md 11)
  const auto& bones = library_->rig()->bones;
  std::vector<pesrig::Quat> local(bones.size());
  for (const bool right : {false, true}) {
    const auto at = std::find(names.begin(), names.end(), holds_flag && !right ? FLAG_HAND_POSE : DEFAULT_HAND_POSE);
    if (at == names.end()) return;
    pesrig::ApplyHandPose(*library_->rig(), *library_->hand_poses(), {{int(at - names.begin()), 1.0f}}, right, local);
  }
  for (int j = pes::kMatchJoints; j < std::min<int>(int(bones.size()), skeleton->get_bone_count()); ++j)
    skeleton->set_bone_pose_rotation(j, Q(local[size_t(j)]));
}

bool PesMatch::BallContinuous() const { return V(before_.ball).distance_squared_to(V(now_.ball)) < kJump_m * kJump_m; }

Vector3 PesMatch::ball_position(double alpha) const {
  const Vector3 to = V(now_.ball);
  return BallContinuous() ? V(before_.ball).lerp(to, real_t(alpha)) : to;
}

Quaternion PesMatch::ball_rotation(double alpha) const {
  if (!ball_known()) return Quaternion();
  const Quaternion to = Q(now_.ball_rotation), from = Q(before_.ball_rotation);
  return BallContinuous() && from.length_squared() > 0 ? from.slerp(to, real_t(alpha)) : to;
}

void PesMatch::shape_net(const Ref<ArrayMesh>& mesh, int net, double alpha) {
  ERR_FAIL_INDEX(net, pes::kMatchNets);
  if (!now_.nets.known || !before_.nets.known) return;
  const auto &to = now_.nets.points[net], &from = before_.nets.points[net];
  const bool still = std::memcmp(to, from, sizeof to) == 0;
  if (still && net_still_[net] == mesh->get_instance_id()) return;
  net_still_[net] = still ? mesh->get_instance_id() : 0;
  PackedByteArray corners;  // a surface's vertex buffer begins with the places, three floats each
  corners.resize(pes::kNetCorners * 3 * int64_t(sizeof(float)));
  float* at = reinterpret_cast<float*>(corners.ptrw());
  for (const uint16_t point : now_.nets.follows[net])
    for (int k = 0; k < 3; ++k) *at++ = Math::lerp(from[point][k], to[point][k], float(alpha));
  mesh->surface_update_vertex_region(0, 0, corners);
}

bool PesMatch::ball_known() const { return Q(now_.ball_rotation).length_squared() > 0; }

Array PesMatch::scene_balls(double alpha) const {
  Array out;
  const pes::SceneBall* const before = before_.objects.ball;
  for (uint32_t i = 0; i < now_.objects.balls; ++i) {
    const pes::SceneBall& ball = now_.objects.ball[i];
    const auto same = [&](const pes::SceneBall& was) {
      return was.slot == ball.slot && V(was.position).distance_squared_to(V(ball.position)) < kJump_m * kJump_m;  // else a new scene placed it
    };
    const pes::SceneBall* found = std::find_if(before, before + before_.objects.balls, same);
    const pes::SceneBall& was = found != before + before_.objects.balls ? *found : ball;
    out.push_back(Transform3D(Basis(Q(was.rotation).slerp(Q(ball.rotation), real_t(alpha))), V(was.position).lerp(V(ball.position), real_t(alpha))));
  }
  return out;
}

Vector2 PesMatch::marker_place(int marker, double alpha) const {
  const pes::MatchHud &a = before_.hud, &b = now_.hud;
  if (marker < 0 || marker >= int(b.markers)) return Vector2();
  const Vector2 to(b.marker_place[marker][0], b.marker_place[marker][1]);
  if (marker >= int(a.markers) || !now_.camera.moved) return to;
  return Vector2(a.marker_place[marker][0], a.marker_place[marker][1]).lerp(to, real_t(alpha));
}
PackedColorArray PesMatch::marker_colours() const {
  PackedColorArray colours;
  for (uint32_t i = 0; i < now_.hud.markers; ++i) {
    const uint8_t* c = now_.hud.marker_colour[i];
    colours.push_back(Color(c[0] / 255.0f, c[1] / 255.0f, c[2] / 255.0f, c[3] / 255.0f));
  }
  return colours;
}
Vector2 PesMatch::tag_place(int side, double alpha) const {
  if (side < 0 || side > 1) return Vector2();
  const pes::MatchHud &a = before_.hud, &b = now_.hud;
  static const Vector2 PICTURE(1920, 1080);  // PES's stage, which the places are given on
  const Vector2 to = Vector2(b.tag_place[side][0], b.tag_place[side][1]) / PICTURE;
  if (!a.tag_shown[side] || !now_.camera.moved || a.plate_number[side] != b.plate_number[side]) return to;
  return (Vector2(a.tag_place[side][0], a.tag_place[side][1]) / PICTURE).lerp(to, real_t(alpha));
}

Array PesMatch::popups() const {
  const pes::MatchPopups& p = now_.popups;
  Array screens;
  for (int i = 0; i < p.screens; ++i) {
    const pes::PopupScreen& from = p.screen[i];
    Array labels, fields;
    for (uint32_t l = 0; l < from.labels; ++l) {
      Dictionary label;
      label["frame"] = from.label[l].frame;
      label["in"] = String::utf8(from.label[l].in);
      label["label"] = String::utf8(from.label[l].label);
      labels.append(label);
    }
    for (int f = 0; f < p.fields; ++f) {
      const pes::PopupField& field = p.field[f];
      if (field.screen != i) continue;
      Dictionary d;
      d["picture"] = field.kind == pes::PopupField::kPicture;
      d["file"] = field.kind == pes::PopupField::kFile;
      d["in"] = String::utf8(field.in);
      d["name"] = String::utf8(field.name);
      d["text"] = String::utf8(field.text);
      d["font"] = field.font;
      d["align"] = field.align;
      d["scale"] = field.scale;
      d["colour"] = Color::from_rgba8(field.colour[0], field.colour[1], field.colour[2], field.colour[3]);
      fields.append(d);
    }
    Dictionary screen;
    screen["movie"] = String::utf8(from.movie);
    screen["labels"] = labels;
    screen["fields"] = fields;
    screens.append(screen);
  }
  return screens;
}

Dictionary PesMatch::debug() const {
  const pes::MatchDebug& m = now_.debug;
  Dictionary d;
  d["owner_state"] = m.owner_state;
  d["owner_step"] = m.owner_step;
  d["replay"] = m.replay != 0;
  d["replay_state"] = m.replay_state;
  d["replay_angle"] = m.replay_angle;
  d["scene"] = m.scene != 0;
  d["scene_step"] = m.scene_step;
  d["scene_file"] = String::utf8(m.scene_file);
  d["waiting"] = m.waiting;
  d["waiting_file"] = String::utf8(m.waiting_file);
  d["lacking_file"] = String::utf8(m.lacking_file);
  d["period"] = now_.hud.period;
  d["frame_ms"] = m.frame_ms;
  d["commit"] = String::utf8(m.commit);
  d["drawn_by"] = PES_BUILD_COMMIT;
  return d;
}

const pes::MovedObject* PesMatch::MovedBefore(const pes::MovedObject& o) const {
  for (uint32_t i = 0; i < before_.moved.count; ++i) {
    const pes::MovedObject& was = before_.moved.object[i];
    if (was.slot == o.slot && was.joints == o.joints && std::strcmp(was.model, o.model) == 0) return &was;
  }
  return nullptr;
}

Array PesMatch::moved_objects(double alpha) const {
  Array out;
  for (uint32_t i = 0; i < now_.moved.count; ++i) {
    const pes::MovedObject& o = now_.moved.object[i];
    const pes::MovedObject* was = MovedBefore(o);
    if (!was || V(was->position).distance_squared_to(V(o.position)) >= kJump_m * kJump_m) was = &o;
    Dictionary d;
    d["model"] = String::utf8(o.model);
    d["skeleton"] = String::utf8(o.skeleton);
    d["transform"] = Transform3D(Basis(Q(was->rotation).slerp(Q(o.rotation), real_t(alpha))), V(was->position).lerp(V(o.position), real_t(alpha)));
    out.push_back(d);
  }
  return out;
}

void PesMatch::pose_scene_object(int index, Skeleton3D* skeleton, double alpha) const {
  ERR_FAIL_COND(!skeleton || index < 0 || uint32_t(index) >= now_.moved.count);
  const pes::MovedObject& o = now_.moved.object[index];
  const pes::MovedObject* was = MovedBefore(o);
  for (uint32_t j = 0; j < o.joints && int(j) < skeleton->get_bone_count(); ++j) {
    const float *at = now_.moved.joint[o.first + j], *turn = now_.moved.rotation[o.first + j];
    const float *at0 = was ? before_.moved.joint[was->first + j] : at, *turn0 = was ? before_.moved.rotation[was->first + j] : turn;
    if (V(at0).distance_squared_to(V(at)) >= kJump_m * kJump_m) at0 = at, turn0 = turn;  // another cut
    skeleton->set_bone_pose_position(int(j), V(at0).lerp(V(at), real_t(alpha)));
    skeleton->set_bone_pose_rotation(int(j), Q(turn0).slerp(Q(turn), real_t(alpha)));
  }
}

Array PesMatch::scene_objects(double alpha) const {
  Array out;
  for (uint32_t i = 0; i < now_.objects.count; ++i) {
    const pes::MatchObject& o = now_.objects.object[i];
    const pes::MatchObject* was = i < before_.objects.count ? &before_.objects.object[i] : &o;
    if (std::strcmp(was->model, o.model) != 0 || V(was->position).distance_squared_to(V(o.position)) >= kJump_m * kJump_m) was = &o;  // a new scene placed it
    Dictionary d;
    d["model"] = String::utf8(o.model);
    d["transform"] = Transform3D(Basis(Q(was->rotation).slerp(Q(o.rotation), real_t(alpha))), V(was->position).lerp(V(o.position), real_t(alpha)));
    out.push_back(d);
  }
  return out;
}

Dictionary PesMatch::hud() const {
  const pes::MatchHud& h = now_.hud;
  const pes::ShownClock clock = pes::ShownClockOf(h);
  Array sides;
  for (int s = 0; s < 2; ++s) {
    Dictionary side;
    const auto kit = [&](int c) { return Color::from_rgba8(h.team_colour[s][c][0], h.team_colour[s][c][1], h.team_colour[s][c][2]); };
    side["team"] = String::utf8(h.team_name[s]);
    side["score"] = h.score[s];
    side["cards"] = h.cards[s];
    side["first_colour"] = kit(0);
    side["second_colour"] = kit(1);
    side["radar_colour"] = Color(h.radar_colour[s][0], h.radar_colour[s][1], h.radar_colour[s][2], h.radar_colour[s][3]);
    side["plate_shown"] = h.plate_shown[s] != 0;
    side["plate_card"] = h.plate_card[s] != 0;
    side["stamina"] = h.stamina[s] / 100.0;
    side["stamina_colour"] = Color::from_rgba8(h.stamina_colour[s][0], h.stamina_colour[s][1], h.stamina_colour[s][2], h.stamina_colour[s][3]);
    side["tag_shown"] = h.tag_shown[s] != 0;
    side["attack_level"] = h.attack_level[s];
    side["tactics"] = h.tactics[s];
    side["man_name"] = String::utf8(h.plate_name[s]);
    side["man_number"] = h.plate_number[s];
    sides.append(side);
  }
  Dictionary d;
  d["sides"] = sides;
  d["left_team"] = h.plate_team[0];
  d["right_team"] = h.plate_team[1];
  d["licence"] = h.licence;
  d["minute"] = clock.minute;
  d["second"] = clock.second;
  d["period"] = int(h.period);
  d["over"] = clock.over;
  d["added_min"] = clock.added_min;
  d["score_shown"] = h.score_shown != 0;
  d["radar_shown"] = h.radar_shown != 0;
  return d;
}

void PesMatch::place_camera(Camera3D* camera, double alpha) const {
  const pes::MatchCamera& to = now_.camera;
  if (!camera || to.fov_rad == 0) return;
  // PES's drawing goes from the last frame's values to this one's the same way, and only while the camera moves.
  const pes::MatchCamera& from = to.moved ? before_.camera : to;
  const real_t t = real_t(alpha);
  camera->look_at_from_position(V(from.eye).lerp(V(to.eye), t), V(from.target).lerp(V(to.target), t), V(from.up).lerp(V(to.up), t));
  camera->set_perspective(Math::rad_to_deg(Math::lerp(from.fov_rad, to.fov_rad, float(t))), to.near_m, to.far_m);
}

Dictionary PesMatch::screens() const {
  PackedInt32Array modes;
  for (const pes::MatchScreens::Mode mode : now_.screens.mode) modes.push_back(int(mode));
  Dictionary d;
  d["modes"] = modes;
  d["goals"] = Vector2i(now_.screens.goals[0], now_.screens.goals[1]);
  return d;
}

PackedInt32Array PesMatch::stands() const {
  const pes::MatchStands& s = now_.camera.stands;
  PackedInt32Array all;
  for (const uint32_t word : {s.tier[0], s.tier[1], s.tier[2], s.board_face, s.board_back, s.in_scenes, s.no_shadow}) all.push_back(int32_t(word));
  return all;
}

bool PesMatch::stand_shown(Vector2i stand) const {
  enum Kind { kLower, kMiddle, kUpper, kCheer, kBoardFace, kBoardBack, kGame = 14, kScene = 15 };  // StadiumModel_Kind
  const pes::MatchStands& s = now_.camera.stands;
  const auto on = [&](uint32_t left_out) { return !(left_out & 1u << (stand.y & 31)); };
  switch (stand.x) {
    case kLower: case kCheer: return on(s.tier[0]);
    case kMiddle: return on(s.tier[1]);
    case kUpper: return on(s.tier[2]);
    case kBoardFace: return on(s.board_face);
    case kBoardBack: return on(s.board_back);
    case kGame: return s.in_scenes == 0;
    case kScene: return s.in_scenes != 0;
    default: return true;
  }
}

}  // namespace godot
