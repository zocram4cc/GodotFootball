#include "pes_match_debug.hpp"

#include <algorithm>
#include <cstring>

#include "build_commit.h"

namespace {

constexpr uint64_t kOwner = 0x1437F89E0, kDirector = 0x1436F3F88;                 // game_mode::MatchListener*; the scenes' director*
constexpr uint64_t kOwnerState = 0x28, kOwnerStep = 0x29, kOwnerReplay = 0x138;   // bytes; match::Replay* while there is one
constexpr uint64_t kReplayState = 0x08, kReplayAngle = 0x0C, kReplayScene = 0x350;  // bytes: +0x0C counts 0, 1, 2 over a goal's three angles
constexpr uint64_t kDirectorScene = 0x1E0;
constexpr uint64_t kSceneStep = 0x1D8, kReplaySceneFile = 0x2B0;                  // both kinds of scene; text, the replay's only

template <class T>
T At(uint64_t va) {
  T v;
  std::memcpy(&v, reinterpret_cast<const void*>(va), sizeof v);
  return v;
}

template <size_t N>
void Put(char (&to)[N], const char* text) {  // the end of a path says more than its start
  const size_t size = std::strlen(text);
  std::strncpy(to, text + (size >= N ? size - N + 1 : 0), N - 1);
}

}  // namespace

void ReadDebug(const MatchRun& run, pes::MatchDebug& out) {
  out = {};
  Put(out.commit, PES_BUILD_COMMIT);
  out.frame_ms = run.frame_ms;
  out.waiting = uint32_t(run.waiting.size());
  if (out.waiting) Put(out.waiting_file, run.waiting.front().c_str());
  Put(out.lacking_file, run.lacking.c_str());
  const uint64_t director = At<uint64_t>(kDirector), scene = director ? At<uint64_t>(director + kDirectorScene) : 0;
  if (scene) {
    out.scene = 1;
    out.scene_step = At<uint32_t>(scene + kSceneStep);
    Put(out.scene_file, run.scene_file.c_str());
  }
  const uint64_t owner = At<uint64_t>(kOwner);
  if (!owner) return;
  out.owner_state = At<uint8_t>(owner + kOwnerState);
  out.owner_step = At<uint8_t>(owner + kOwnerStep);
  const uint64_t replay = At<uint64_t>(owner + kOwnerReplay);
  if (!replay) return;
  out.replay = 1;
  out.replay_state = At<uint8_t>(replay + kReplayState);
  out.replay_angle = At<uint8_t>(replay + kReplayAngle);
  if (const uint64_t cut = At<uint64_t>(replay + kReplayScene)) {
    out.scene = 1;
    out.scene_step = At<uint32_t>(cut + kSceneStep);
    char file[sizeof out.scene_file] = {};
    std::strncpy(file, reinterpret_cast<const char*>(cut + kReplaySceneFile), sizeof file - 1);
    Put(out.scene_file, file);
  }
}
