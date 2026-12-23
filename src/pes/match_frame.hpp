// One frame of PES's own match, as apps/pes_match writes it to its standard output and PesMatch (src/gdext) reads it: what Godot draws.
// PES's axes are Godot's: x right, y up, metres.
#pragma once

#include <cstdint>

namespace pes {

inline constexpr uint32_t kMatchFrameMagic = 0x31464D50;  // "PMF1"
inline constexpr int kMatchMen = 25;                      // 11 home, 11 away, the referee and his two assistants
inline constexpr int kMatchPlayers = 22;
inline constexpr int kMatchJoints = 20;                   // the anim skeleton's body joints, in the rig's joint order

struct MatchMan {
  uint32_t present = 0;
  uint32_t id = 0;  // PES's player number (a player's team is id / 100); an official's own number
  float position[3] = {};
  float heading_rad = 0;  // 0 faces +z
  // Model space, before the heading: each joint's position, and its rotation (x, y, z, w) in PES's bone frame (pesrig::LocalPose).
  float joint[kMatchJoints][3] = {};
  float rotation[kMatchJoints][4] = {};
};

// How PES dresses the men (docs/ports/pes-port-MatchPeople.md).
inline constexpr int kUniformSlots = 4;      // home, home keeper, away, away keeper
inline constexpr int kLookBytes = 72;        // PES's appearance record (pes::AppearanceRecord)
inline constexpr int kPrintNameBytes = 64;   // PES keeps 61
struct MatchPeople {
  uint32_t kit[kUniformSlots] = {};          // PES's kit ids: team << 14 | keeper << 7 | index
  char official_kit[128] = {};               // the officials' kit config, a VFS path
  uint32_t number[kMatchPlayers] = {};       // shirt number
  char name[kMatchPlayers][kPrintNameBytes] = {};  // print name, UTF-8
  uint8_t look[kMatchPlayers][kLookBytes] = {};
};

struct MatchFrame {
  uint32_t magic = kMatchFrameMagic;
  uint32_t number = 0;  // from 1
  float ball[3] = {};
  MatchMan men[kMatchMen];
  MatchPeople people;
};

}  // namespace pes
