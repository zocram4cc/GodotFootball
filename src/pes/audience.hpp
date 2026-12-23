#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "pes/types.hpp"

// PES's crowd (docs/ports/pes-port-MatchAudience.md): a stadium's audiarea.bin and who sits where, as
// cobra::rd::AudienceArea / Audience build it.
namespace pes {

inline constexpr int kAudienceSides = 4, kAudienceTiers = 3;
inline constexpr int kAudienceAwaySide = 3;  // PES marks slots 9..11 apart (0x141ad09e6): the +x stand

// One 96-byte record: a sloped quad of seat rows.
struct AudienceRow {
  int side = 0;       // 0 +z, 1 -z, 2 -x, 3 +x (slot / 3, 0x141ad0630)
  int block = 0;      // running number of the sub-block the record lies in
  float tenRows = 0;  // rows / 10
  float share[2] = {};  // the two layouts' support value of this quad (see AudienceSeatsOf)
  Vec3 corner[4];       // front, back, back, front: A, B, C, D
};

std::optional<std::vector<AudienceRow>> ParseAudienceArea(std::span<const uint8_t> blob, std::string* error);

// The crowd's Havok skeleton (mob_high_skeletons.hkx): its bones in the order of a crowd motion's units,
// with the reference pose the motions' rotations are turns of (arms out, legs straight).
struct HavokBone {
  std::string name;
  int parent = -1;  // earlier in the list
  Quat rotation;    // local
};
std::optional<std::vector<HavokBone>> ParseHavokSkeleton(std::span<const uint8_t> blob, std::string* error);

struct AudienceSeat {
  Vec3 pos;           // the spectator's feet, Fox space (metres)
  float yaw = 0;      // about +Y; the models face +z
  int block = 0;
  uint8_t model = 0;    // index into the spectator models
  uint8_t face = 0;     // cell of the face atlas
  uint8_t clothes = 0;  // cell of the clothes mask atlas
  uint8_t colour = 0;   // column of the clothes palette
  uint8_t teamColour = 0;  // 0 own clothes, 1-2 home colours, 3-4 away colours
  uint8_t shirt = 0;       // 1: wears his team's shirt
  uint8_t away = 0;        // sits with the away support
};

// Every seat of every row, in PES's order of rows and seats. `layout` picks share[0] or [1].
std::vector<AudienceSeat> AudienceSeatsOf(std::span<const AudienceRow> rows, int layout, int models);

}  // namespace pes
