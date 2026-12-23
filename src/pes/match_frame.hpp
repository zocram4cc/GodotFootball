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

// The camera PES draws this frame through, whichever of its cameras that is: in play, kick-off, a scene's, the replay's.
struct MatchCamera {
  float eye[3] = {};
  float target[3] = {};
  float up[3] = {};
  float fov_rad = 0;  // the picture's height at 16:9; 0: PES has no camera
  float near_m = 0, far_m = 0;
  uint32_t moved = 0;  // 1: it moved here from the last frame's place; 0: a cut
  float kept = 0;      // how much the picture PES keeps from before a change of scene covers this one: 1 wholly, 0 not
};

struct MatchFrame {
  uint32_t magic = kMatchFrameMagic;
  uint32_t number = 0;  // from 1
  float ball[3] = {};
  MatchMan men[kMatchMen];
  MatchCamera camera;
};

}  // namespace pes
