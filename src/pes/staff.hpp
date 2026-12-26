#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "pes/ask.hpp"
#include "pes/stadium.hpp"

// The people and things round the pitch, from two packs of a stadium (docs/re/pes-re-pitch-people.md): the staff pack's stewards,
// ball boys, walkers, coaches, cameramen and camera cranes play clips; the scarecrow pack's photographers, TV cameras, benches and
// the people baked into one mesh a side stand still.
namespace pes {

// The fox2 "kind" of the two that have a visibility flag of their own.
inline constexpr uint32_t kStaffCoach = 11, kStaffCrane = 12;
// The fox2 "demoGroup": which flag of a cut's DemoPlayEnvData shows the others.
inline constexpr uint32_t kStaffBench = 1, kStaffRoute = 2, kStaffStand = 3, kStaffCameramen = 4, kStaffOthers = 5;

// One "StadiumAnime": the clips its men play and what they are read with. All pack members.
struct StaffAnime {
  std::vector<std::string> clips;  // .gani
  std::string skeleton;            // .skl, the models' bind
  std::string animSkeleton;        // .ask, the clips' rest pose
  std::string rig;                 // .frig, which track turns which bone
};

struct StaffMan {
  std::string model;  // .fmdl member of the pack
  Transform transform;
  uint32_t kind = 0;
  uint32_t group = 0;      // "demoGroup"
  uint32_t direction = 0;  // the side of the pitch: 0 main, 1 back, 2 left, 3 right
  int anime = -1;          // Staff::animes, -1: stands still
  int place = 0;           // his number among the anime's men
  float turn_deg = 0;      // how far he turns after the ball, either way, and how fast ("LimitedRotatableObjectLinks")
  float turn_degps = 0;
};

struct Staff {
  std::vector<StaffAnime> animes;
  std::vector<StaffMan> men;
};

// The two packs of a stadium: the people are not in its scene. ponytail: the `_cl` twins (arm bands for bibs, Champions League by
// their files' names) are not chosen; an exhibition match takes these.
std::array<std::string, 2> StaffPacks(int stadiumId);  // staff, scarecrow
// The fans' banners and boards, a pack of the same kind: one StadiumModel a side and tier. PES loaded `_h_a1` in every
// capture read; its `_h_a2` gives the away team the left half (OPEN: what picks it).
std::string CheerPack(int stadiumId);

// Everything a pack's .fpkd places (the fox2 files beside the .fpk).
std::optional<Staff> ReadStaff(std::span<const uint8_t> fpkd, std::string* error);

// How a track of the rig turns its bone (.frig unit types; docs/re/pes-re-collision.md 2 has the player's rig).
enum class StaffTurn : uint8_t {
  None,         // no track
  Model,        // type 2: the quaternion is the bone's turn in model space
  Local,        // type 4: relative to the parent's
  ModelPlaced,  // types 5 and 7: model space, and the track's second segment is the bone's place
};

struct StaffTrack {
  StaffTurn turn = StaffTurn::None;
  int unit = -1;  // gani unit
};

// Per bone of `skeleton`, the gani unit that drives it. The rig names bones by StrCode32.
std::optional<std::vector<StaffTrack>> ParseStaffRig(std::span<const uint8_t> frig, std::span<const AskBone> skeleton,
                                                     std::string* error);

}  // namespace pes
