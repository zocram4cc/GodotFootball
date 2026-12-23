#include "gdext/pes_match.hpp"

#include <fcntl.h>
#include <signal.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <cstring>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include "pes/shown_clock.hpp"
#include "rig/clip_pose.hpp"

extern char** environ;

namespace godot {
namespace {

constexpr float kJump_m = 2.0f;  // further than anything moves in 1/54 s (a shot of 60 m/s: 1.1 m): a restart placed it

Vector3 V(const float* p) { return Vector3(p[0], p[1], p[2]); }
Vector3 V(const pesrig::Vec3& p) { return Vector3(p.x, p.y, p.z); }
Quaternion Q(const pesrig::Quat& q) { return Quaternion(q.x, q.y, q.z, q.w); }

}  // namespace

void PesMatch::_bind_methods() {
  ClassDB::bind_method(D_METHOD("start", "library", "program", "state", "image"), &PesMatch::start);
  ClassDB::bind_method(D_METHOD("step"), &PesMatch::step);
  ClassDB::bind_method(D_METHOD("frame_number"), &PesMatch::frame_number);
  ClassDB::bind_method(D_METHOD("man_count"), &PesMatch::man_count);
  ClassDB::bind_method(D_METHOD("man_present", "index"), &PesMatch::man_present);
  ClassDB::bind_method(D_METHOD("man_id", "index"), &PesMatch::man_id);
  ClassDB::bind_method(D_METHOD("man_position", "index", "alpha"), &PesMatch::man_position);
  ClassDB::bind_method(D_METHOD("man_heading", "index", "alpha"), &PesMatch::man_heading);
  ClassDB::bind_method(D_METHOD("pose", "index", "skeleton", "alpha"), &PesMatch::pose);
  ClassDB::bind_method(D_METHOD("rest_hands", "skeleton"), &PesMatch::rest_hands);
  ClassDB::bind_method(D_METHOD("ball_position", "alpha"), &PesMatch::ball_position);
  ClassDB::bind_method(D_METHOD("hud"), &PesMatch::hud);
}

PesMatch::~PesMatch() { Stop(); }

void PesMatch::Stop() {
  if (pipe_ >= 0) close(pipe_);
  pipe_ = -1;
  if (child_ > 0) {
    kill(child_, SIGKILL);
    waitpid(child_, nullptr, 0);
  }
  child_ = -1;
}

Error PesMatch::start(const Ref<PesLibrary>& library, const String& program, const String& state, const String& image) {
  Stop();
  if (library.is_null() || !library->rig()) {
    UtilityFunctions::push_error("PesMatch: library is not open");
    return ERR_UNCONFIGURED;
  }
  library_ = library;
  int ends[2];
  if (pipe2(ends, O_CLOEXEC) != 0) return ERR_CANT_CREATE;
  std::string path = FromGd(program), from = FromGd(state), exe = FromGd(image);
  char* argv[] = {path.data(), from.data(), exe.data(), nullptr};
  posix_spawn_file_actions_t files;
  posix_spawn_file_actions_init(&files);
  posix_spawn_file_actions_adddup2(&files, ends[1], STDOUT_FILENO);
  // Whatever Godot does with SIGPIPE, the program ends when the pipe closes.
  posix_spawnattr_t attributes;
  posix_spawnattr_init(&attributes);
  sigset_t defaults;
  sigemptyset(&defaults);
  sigaddset(&defaults, SIGPIPE);
  posix_spawnattr_setsigdefault(&attributes, &defaults);
  posix_spawnattr_setflags(&attributes, POSIX_SPAWN_SETSIGDEF);
  const int failed = posix_spawn(&child_, path.c_str(), &files, &attributes, argv, environ);
  posix_spawnattr_destroy(&attributes);
  posix_spawn_file_actions_destroy(&files);
  close(ends[1]);
  pipe_ = ends[0];
  if (failed) {
    child_ = -1;
    Stop();
    UtilityFunctions::push_error("PesMatch: cannot run ", program, ": ", strerror(failed));
    return ERR_CANT_FORK;
  }
  now_ = {};
  const Error first = step();
  before_ = now_;
  posesBefore_ = posesNow_;
  return first;
}

Error PesMatch::step() {
  if (pipe_ < 0) return ERR_UNCONFIGURED;
  before_ = now_;
  posesBefore_ = posesNow_;
  pes::MatchFrame next;
  char* p = reinterpret_cast<char*>(&next);
  for (size_t left = sizeof next; left > 0;) {
    const ssize_t n = read(pipe_, p, left);
    if (n < 0 && errno == EINTR) continue;
    if (n <= 0) {
      Stop();
      return ERR_FILE_EOF;
    }
    p += n;
    left -= size_t(n);
  }
  if (next.magic != pes::kMatchFrameMagic) {
    UtilityFunctions::push_error("PesMatch: the program writes another frame format; build both together");
    Stop();
    return ERR_FILE_UNRECOGNIZED;
  }
  now_ = next;
  for (int i = 0; i < pes::kMatchMen; ++i)
    if (now_.men[i].present) posesNow_[size_t(i)] = pesrig::LocalPoseOf(*library_->rig(), now_.men[i]);
  return OK;
}

bool PesMatch::Continuous(int index) const {
  const pes::MatchMan &a = before_.men[index], &b = now_.men[index];
  return a.present && a.id == b.id && V(a.position).distance_squared_to(V(b.position)) < kJump_m * kJump_m;
}

bool PesMatch::man_present(int index) const { return Known(index) && now_.men[index].present; }
int PesMatch::man_id(int index) const { return Known(index) ? int(now_.men[index].id) : 0; }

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

void PesMatch::pose(int index, Skeleton3D* skeleton, double alpha) const {
  if (!man_present(index) || !skeleton || skeleton->get_bone_count() < pes::kMatchJoints) return;
  const pesrig::LocalPose& to = posesNow_[size_t(index)];
  const pesrig::LocalPose& from = Continuous(index) ? posesBefore_[size_t(index)] : to;
  for (int j = 0; j < pes::kMatchJoints; ++j) {
    skeleton->set_bone_pose_position(j, V(from.position[size_t(j)]).lerp(V(to.position[size_t(j)]), real_t(alpha)));
    skeleton->set_bone_pose_rotation(j, Q(from.rotation[size_t(j)]).slerp(Q(to.rotation[size_t(j)]), real_t(alpha)));
  }
}

void PesMatch::rest_hands(Skeleton3D* skeleton) const {
  if (!skeleton || library_.is_null() || !library_->hand_sequences() || !library_->hand_poses()) return;
  static constexpr const char* DEFAULT_HAND_POSE = "normal3";  // the engine's track default (FUN_141eb6840)
  const auto& names = library_->hand_sequences()->poses;
  const auto at = std::find(names.begin(), names.end(), DEFAULT_HAND_POSE);
  if (at == names.end()) return;
  const auto& bones = library_->rig()->bones;
  std::vector<pesrig::Quat> local(bones.size());
  for (const bool right : {false, true})
    pesrig::ApplyHandPose(*library_->rig(), *library_->hand_poses(), {{int(at - names.begin()), 1.0f}}, right, local);
  for (int j = pes::kMatchJoints; j < std::min<int>(int(bones.size()), skeleton->get_bone_count()); ++j)
    skeleton->set_bone_pose_rotation(j, Q(local[size_t(j)]));
}

Vector3 PesMatch::ball_position(double alpha) const {
  const Vector3 from = V(before_.ball), to = V(now_.ball);
  return from.distance_squared_to(to) < kJump_m * kJump_m ? from.lerp(to, real_t(alpha)) : to;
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
    side["attack_level"] = h.attack_level[s];
    side["tactics"] = h.tactics[s];
    side["man_name"] = String::utf8(h.plate_name[s]);
    side["man_number"] = h.plate_number[s];
    sides.append(side);
  }
  Dictionary d;
  d["sides"] = sides;
  d["licence"] = h.licence;
  d["minute"] = clock.minute;
  d["second"] = clock.second;
  d["over"] = clock.over;
  d["added_min"] = clock.added_min;
  d["score_shown"] = h.score_shown != 0;
  d["radar_shown"] = h.radar_shown != 0;
  return d;
}

}  // namespace godot
