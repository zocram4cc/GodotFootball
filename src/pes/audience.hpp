#pragma once

#include <array>
#include <cstdint>
#include <map>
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
  int tier = 0;       // 0 lower, 1 middle, 2 upper (slot % 3)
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

// What PES draws for one man (0x141a3e430): bytes 0x21-0x27 of his 48-byte record.
struct AudienceMan {
  uint8_t teamColour = 0;  // +0x21: 0 own clothes, 1-2 home colours, 3-4 away colours
  uint8_t clothes = 0;     // +0x22: cell of the clothes mask atlas, 0..63
  uint8_t face = 0;        // +0x23: cell of the face atlas, 0..39
  uint8_t shirt = 0;       // +0x24 bits 0-1: 0 no team shirt, 1 or 2 which of the two
  bool half = false;       // +0x24 bit 3; no shader of the crowd's bodies reads it
  uint8_t colour = 0;      // +0x26: column of the clothes palette, 0..127
  uint8_t third = 0;       // +0x27: 0..2; no shader of the crowd's bodies reads it
  // +0x24 bit 6 and the w of his place, set for 69 in 100. PES draws him either way (its picture of a captured match
  // has every seat taken); what it is for is open.
  bool flagged = false;
};
// `seed` is PES's generator (AudienceImpl + 0x1CC), `body` 0..13 in audi_model.fpk's order (record +0x25 is one
// more), `supporters` the percentage of the quad's men who support its side.
AudienceMan DrawAudienceMan(uint32_t& seed, int body, bool home, int supporters);

// A team's two supporter colours (RGB), as PES's crowd holds them: the first colour of its first kit and of its
// second, out of UniColor.bin. They are row 15 of the crowd's palette.
std::optional<std::array<std::array<uint8_t, 3>, 2>> AudienceTeamColours(std::span<const uint8_t> uniColor, int team);

// The match's weather and season pick the bodies PES dresses its crowd in.
struct AudienceWeather {
  bool winter = false, rain = false;  // rain: any weather but fine
};
int DrawAudienceBody(uint32_t& seed, AudienceWeather weather);

struct AudienceSeat {
  Vec3 pos;           // the spectator's feet, Fox space (metres)
  float yaw = 0;      // about +Y; the models face +z
  int block = 0;
  uint8_t body = 0;      // index into audi_model.fpk's bodies
  uint8_t away = 0;      // sits with the away support (+0x24 bit 2)
  uint8_t standing = 0;  // on a standing quad
  AudienceMan man;
};

// The crowd's animation data (common/mob/audience_BB). A .bin of it is a WESYS pack of XML files.
std::optional<std::map<std::string, std::string>> ParseAnimePack(std::span<const uint8_t> blob, std::string* error);

// One order of an anime set (animeSet/audi_animeset.bin): the graph a model of this number plays.
struct AnimeOrder {
  std::string transition;
  int blendFrames = 0;
};
std::vector<AnimeOrder> ParseAnimeSet(const std::string& xml);

// mob_anime_control.xml: for each sound cue the anime sets the home and the away support take up ("" none).
std::map<std::string, std::array<std::string, 2>> ParseAnimeControl(const std::string& xml);

// A graph of transitionTable/audi_transition.bin: node 0 is the entry; a node without a clip is an entry or an end.
struct AnimeNode {
  std::string clip;  // motion name, without .gani
  std::vector<int> next;
  int blendFrames = 0, loopMin = 1, loopMax = 1;
};
std::vector<AnimeNode> ParseTransition(const std::string& xml);

// One slot's way through a graph: the clip it plays and the one it fades from, in motion frames.
struct AnimePlayer {
  const std::vector<AnimeNode>* graph = nullptr;
  int node = 0, clip = -1, from = -1;  // clip indices of the caller's list
  double start = 0, end = 0, fromStart = 0, blend = 0;
  uint32_t seed = 1;

  // Takes `graph` up at `now`, fading over `blendFrames`. `clips[node]` is each node's clip index.
  void Play(const std::vector<AnimeNode>& g, const std::vector<int>& clips, const std::vector<int>& lengths, double now,
            double blendFrames);
  // Moves on until `now`; false once the graph has ended.
  bool Advance(const std::vector<int>& clips, const std::vector<int>& lengths, double now);
};

// Every seat of every row, in PES's order of rows and seats. `layout` picks share[0] or [1].
std::vector<AudienceSeat> AudienceSeatsOf(std::span<const AudienceRow> rows, int layout, AudienceWeather weather);

}  // namespace pes
