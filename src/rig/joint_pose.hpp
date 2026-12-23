#pragma once

#include <array>

#include "pes/match_frame.hpp"
#include "rig/rig.hpp"

namespace pesrig {

// The rig's body joints relative to their parents.
struct LocalPose {
  std::array<Vec3, pes::kMatchJoints> position;
  std::array<Quat, pes::kMatchJoints> rotation;
};

// A pose PES's anime engine finished, on the rig. The engine turns each joint in a bone frame (x along the bone), the rig in the anim
// skeleton's world-aligned one; the two differ by a fixed rotation per joint. The positions are PES's, so a man keeps his own height.
LocalPose LocalPoseOf(const Rig& rig, const pes::MatchMan& man);

// That rotation, from the bone frame to the anim skeleton's: the joint's bind rotation in body.skl, carried to the anim pose by W.
Quat BoneFrameOf(const RigBone& bone);

// The fingers PES's renderer gets for a man (pes::MatchHands), as rotations relative to their parent joints; side 0 left, 1 right.
std::array<Quat, pes::kFingerJoints> LocalFingersOf(const Rig& rig, const float (&finger)[pes::kFingerJoints][4], bool right);

}  // namespace pesrig
