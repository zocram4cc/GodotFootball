#include "rig/joint_pose.hpp"

#include <algorithm>
#include <cmath>

#include "rig/clip_pose.hpp"

namespace pesrig {
namespace {

Quat Mul(const Quat& a, const Quat& b) {
  return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
          a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
Quat Inverse(const Quat& q) { return {-q.x, -q.y, -q.z, q.w}; }
Vec3 Rotate(const Quat& q, const Vec3& v) {
  const Quat r = Mul(Mul(q, {v.x, v.y, v.z, 0}), Inverse(q));
  return {r.x, r.y, r.z};
}
Quat Normalized(const Quat& q) {
  const float n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
  return {q.x / n, q.y / n, q.z / n, q.w / n};
}

}  // namespace

// The renderer skins with (joint's turn) x (inverse render bind), our mesh skins with (anim frame's turn) x W x (inverse render
// position): the two are the same for exactly this frame.
Quat BoneFrameOf(const RigBone& bone) {
  const auto& r = bone.renderGlobalRot;  // row-major
  // Off the largest of the four components, so the root is never of a small number.
  const float four[4] = {1 + r[0] - r[4] - r[8], 1 - r[0] + r[4] - r[8], 1 - r[0] - r[4] + r[8], 1 + r[0] + r[4] + r[8]};
  const float yz = r[7] + r[5], zy = r[7] - r[5], xz = r[2] + r[6], zx = r[2] - r[6], xy = r[3] + r[1], yx = r[3] - r[1];
  Quat bind;
  switch (std::max_element(four, four + 4) - four) {
    case 0: bind = {four[0], xy, xz, zy}; break;
    case 1: bind = {xy, four[1], yz, zx}; break;
    case 2: bind = {xz, yz, four[2], yx}; break;
    default: bind = {zy, zx, yx, four[3]}; break;
  }
  return Mul(bone.align, Normalized(bind));
}

LocalPose LocalPoseOf(const Rig& rig, const pes::MatchMan& man) {
  LocalPose out;
  std::array<Quat, pes::kMatchJoints> world;
  for (int j = 0; j < pes::kMatchJoints; ++j) {
    const float* q = man.rotation[j];
    const float* p = man.joint[j];
    world[j] = Normalized(Mul({q[0], q[1], q[2], q[3]}, Inverse(BoneFrameOf(rig.bones[size_t(j)]))));
    const int parent = rig.bones[size_t(j)].parent;
    if (parent < 0) {
      out.position[j] = {p[0], p[1], p[2]};
      out.rotation[j] = world[j];
      continue;
    }
    const Quat back = Inverse(world[parent]);  // a parent comes before its children
    const float* from = man.joint[parent];
    out.position[j] = Rotate(back, {p[0] - from[0], p[1] - from[1], p[2] - from[2]});
    out.rotation[j] = Mul(back, world[j]);
  }
  return out;
}

std::array<Quat, pes::kFingerJoints> LocalFingersOf(const Rig& rig, const float (&finger)[pes::kFingerJoints][4], bool right) {
  // From a finger joint's bone frame (x along the bone) to the hand skeleton's: PES's resting hands in memory against the clip they rest in,
  // Hand/Animations/normal2.gani (docs/ports/pes-port-MatchCamera.md 8). A finger's joints share one frame, as straight bones must.
  static constexpr Quat kFrame[pes::kFingerJoints] = {
      {-0.0905f, -0.2528f, 0.3477f, 0.8984f},
      {0.4830f, 0.1220f, 0.3135f, 0.8084f},
      {0.4830f, 0.1220f, 0.3135f, 0.8084f},
      {-0.0546f, -0.0967f, 0.2709f, 0.9562f},
      {-0.0232f, -0.0985f, 0.1098f, 0.9888f},
      {-0.0236f, -0.0990f, 0.1103f, 0.9887f},
      {-0.0233f, -0.0986f, 0.1098f, 0.9888f},
      {0.0003f, -0.0785f, 0.0043f, 0.9969f},
      {-0.0279f, -0.0808f, -0.0100f, 0.9963f},
      {-0.0380f, -0.0806f, -0.0218f, 0.9958f},
      {-0.0495f, -0.0806f, -0.0257f, 0.9952f},
      {0.0040f, -0.0202f, -0.1842f, 0.9827f},
      {0.0167f, -0.0823f, -0.1901f, 0.9782f},
      {0.0169f, -0.0826f, -0.1910f, 0.9780f},
      {0.0168f, -0.0824f, -0.1904f, 0.9781f},
      {-0.0023f, -0.1111f, -0.2186f, 0.9695f},
      {-0.0014f, -0.0782f, -0.0984f, 0.9921f},
      {-0.0062f, -0.0779f, -0.1020f, 0.9917f},
      {-0.0096f, -0.0776f, -0.1021f, 0.9917f},
  };
  // Thumb, index, middle, little and ring finger: the thumb has no fourth joint.
  static constexpr int kParent[pes::kFingerJoints] = {-1, 0, 1, -1, 3, 4, 5, -1, 7, 8, 9, -1, 11, 12, 13, -1, 15, 16, 17};
  std::array<Quat, pes::kFingerJoints> hand, local;
  for (int j = 0; j < pes::kFingerJoints; ++j) {
    const float* q = finger[j];
    hand[j] = Normalized(Mul({q[0], q[1], q[2], q[3]}, Inverse(kFrame[j])));
    const Quat l = kParent[j] < 0 ? hand[j] : Mul(Inverse(hand[kParent[j]]), hand[j]);
    local[j] = OnTheHand(rig, right, right ? Quat{l.x, -l.y, -l.z, l.w} : l);
  }
  return local;
}

}  // namespace pesrig
