#include "pes_match_builds.hpp"

#include <array>
#include <cstring>
#include <unordered_map>

#include "pes/strcode.hpp"
#include "pes_match_addresses.hpp"
#include "pes_match_process.hpp"
#include "rig/rig_names.hpp"

namespace {

// PES's own functions on the body data a match::Player carries (docs/re/pes-re-physique.md): his height in cm, his weight, fourteen sliders, and a
// byte that asks for the standard body.
constexpr uint64_t kPlayerId = 0x20, kPlayerBody = 0x784, kBody_bytes = 0x41;
constexpr uint64_t kSizeOfBody = 0x14195CA70;     // (body), a float
constexpr uint64_t kStretchOfBone = 0x14195C830;  // (body, four floats it writes, the bone's name as StrCode32)

struct Build {
  std::array<uint8_t, kBody_bytes> body{};
  float size = 0;
  float stretch[pes::kMatchJoints][3] = {};
};

Build BuildOf(uint64_t body) {
  static const auto bones = [] {
    std::array<uint32_t, pes::kMatchJoints> names{};
    for (size_t j = 0; j < names.size(); ++j) names[j] = pes::StrCode32(pesrig::RigNodeNames()[j].pesBone);
    return names;
  }();
  Build build;
  std::memcpy(build.body.data(), reinterpret_cast<const void*>(body), kBody_bytes);
  CallPes(kSizeOfBody, {body});
  build.size = g_cpu.x_f32(0);
  for (int j = 0; j < pes::kMatchJoints; ++j) {
    alignas(16) static float stretch[4];
    CallPes(kStretchOfBone, {body, reinterpret_cast<uint64_t>(stretch), bones[size_t(j)]});
    std::memcpy(build.stretch[j], stretch, sizeof build.stretch[j]);
  }
  return build;
}

}  // namespace

// By PES's player number: in a replay and in a scene the men are other objects than the match's players, who carry the data.
void ReadBuilds(pes::MatchFrame& frame) {
  static std::unordered_map<uint32_t, Build> known;
  for (uint64_t i = 0; i < uint64_t(pes::kMatchPlayers); ++i) {
    const uint64_t player = At<uint64_t>(kMenSlots + 8 * i);
    const uint32_t id = player ? At<uint32_t>(player + kPlayerId) : 0;
    if (!id) continue;
    Build& build = known[id];
    if (build.size == 0 || std::memcmp(build.body.data(), reinterpret_cast<const void*>(player + kPlayerBody), kBody_bytes)) build = BuildOf(player + kPlayerBody);
  }
  for (pes::MatchMan& man : frame.men)
    if (const auto found = known.find(man.id); found != known.end()) {
      man.size = found->second.size;
      std::memcpy(man.stretch, found->second.stretch, sizeof man.stretch);
    }
}
