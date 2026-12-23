// A pose in the layout of PES's anime engine, put on the rig.
#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <string>

#include "rig/joint_pose.hpp"
#include "rig/rig_names.hpp"

namespace {

using pesrig::Quat;
using pesrig::Vec3;

constexpr float kHeight = 1.05f;  // a man taller than the rig

Quat Mul(const Quat& a, const Quat& b) {
  return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
          a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
Vec3 Rotate(const Quat& q, const Vec3& v) {
  const Quat r = Mul(Mul(q, {v.x, v.y, v.z, 0}), {-q.x, -q.y, -q.z, q.w});
  return {r.x, r.y, r.z};
}

// The rig's body hierarchy with a rest offset of its own for every joint.
pesrig::Rig MakeRig() {
  pesrig::Rig rig;
  const auto& names = pesrig::RigNodeNames();
  for (int j = 0; j < pes::kMatchJoints; ++j) {
    pesrig::RigBone b;
    b.gfName = names[size_t(j)].gfName;
    for (int p = 0; p < j; ++p)
      if (names[size_t(p)].gfName == names[size_t(j)].gfParent) b.parent = p;
    b.animLocalPos = {0.01f * float(j), 0.1f + 0.02f * float(j), -0.03f * float(j % 3)};
    rig.bones.push_back(b);
  }
  return rig;
}

// What the engine holds for a man whose rig joints have these local rotations.
pes::MatchMan EnginePose(const pesrig::Rig& rig, const std::array<Quat, pes::kMatchJoints>& local) {
  pes::MatchMan man;
  std::array<Quat, pes::kMatchJoints> world;
  for (int j = 0; j < pes::kMatchJoints; ++j) {
    const pesrig::RigBone& b = rig.bones[size_t(j)];
    Vec3 at{b.animLocalPos.x * kHeight, b.animLocalPos.y * kHeight, b.animLocalPos.z * kHeight};
    world[size_t(j)] = local[size_t(j)];
    if (b.parent >= 0) {
      const Quat& up = world[size_t(b.parent)];
      const float* from = man.joint[b.parent];
      at = Rotate(up, at);
      at = {at.x + from[0], at.y + from[1], at.z + from[2]};
      world[size_t(j)] = Mul(up, local[size_t(j)]);
    }
    const Quat engine = Mul(world[size_t(j)], pesrig::BoneFrameOf(j));
    const float p[3] = {at.x, at.y, at.z}, q[4] = {engine.x, engine.y, engine.z, engine.w};
    std::copy(p, p + 3, man.joint[j]);
    std::copy(q, q + 4, man.rotation[j]);
  }
  return man;
}

TEST(PesJointPose, EveryJointComesBackWithItsOwnTurnAndTheMansHeight) {
  const pesrig::Rig rig = MakeRig();
  std::array<Quat, pes::kMatchJoints> local;
  for (int j = 0; j < pes::kMatchJoints; ++j) {
    const float half = 0.05f * float(j + 1);  // a different turn about a different axis for each joint
    const Vec3 axis = j % 3 == 0 ? Vec3{1, 0, 0} : j % 3 == 1 ? Vec3{0, 1, 0} : Vec3{0, 0, 1};
    local[size_t(j)] = {axis.x * std::sin(half), axis.y * std::sin(half), axis.z * std::sin(half), std::cos(half)};
  }
  const pesrig::LocalPose pose = pesrig::LocalPoseOf(rig, EnginePose(rig, local));
  for (int j = 0; j < pes::kMatchJoints; ++j) {
    const Quat &q = pose.rotation[size_t(j)], &want = local[size_t(j)];
    const float same = std::abs(q.x * want.x + q.y * want.y + q.z * want.z + q.w * want.w);
    EXPECT_NEAR(same, 1.0f, 1e-5f) << rig.bones[size_t(j)].gfName;
    const Vec3 &at = pose.position[size_t(j)], &rest = rig.bones[size_t(j)].animLocalPos;
    EXPECT_NEAR(at.x, rest.x * kHeight, 1e-5f) << rig.bones[size_t(j)].gfName;
    EXPECT_NEAR(at.y, rest.y * kHeight, 1e-5f) << rig.bones[size_t(j)].gfName;
    EXPECT_NEAR(at.z, rest.z * kHeight, 1e-5f) << rig.bones[size_t(j)].gfName;
  }
}

// The table is mirror-symmetric: a left bone's frame seen in the mirror is its partner's, with the bone's x reversed on the arms.
TEST(PesJointPose, TheBonesPointAwayFromTheirParents) {
  const Vec3 along{1, 0, 0};
  EXPECT_LT(Rotate(pesrig::BoneFrameOf(2), along).y, -0.99f);   // thighs and shins hang down
  EXPECT_LT(Rotate(pesrig::BoneFrameOf(6), along).y, -0.99f);
  EXPECT_GT(Rotate(pesrig::BoneFrameOf(9), along).y, 0.99f);    // the spine points up
  EXPECT_GT(Rotate(pesrig::BoneFrameOf(13), along).x, 0.99f);   // the left arm to +x, the right to -x
  EXPECT_LT(Rotate(pesrig::BoneFrameOf(17), along).x, -0.99f);
  EXPECT_LT(Rotate(pesrig::BoneFrameOf(16), along).x, -0.99f);
}

// Turning the whole hand turns each finger's first joint only, and the right hand mirrors the left one in x.
TEST(PesJointPose, FingersHangOnTheirParents) {
  const auto unit = [](Quat q) {
    const float n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    return Quat{q.x / n, q.y / n, q.z / n, q.w / n};
  };
  const Quat turn = unit({0.2f, -0.5f, 0.1f, 0.8f});
  float still[pes::kFingerJoints][4], turned[pes::kFingerJoints][4];
  for (int j = 0; j < pes::kFingerJoints; ++j) {
    const Quat q = unit({0.02f * float(j), -0.05f * float(j), 0.1f, 0.9f}), r = Mul(turn, q);
    const float a[4] = {q.x, q.y, q.z, q.w}, b[4] = {r.x, r.y, r.z, r.w};
    std::copy(a, a + 4, still[j]);
    std::copy(b, b + 4, turned[j]);
  }
  const auto left = pesrig::LocalFingersOf(still, false), moved = pesrig::LocalFingersOf(turned, false), right = pesrig::LocalFingersOf(still, true);
  for (int j = 0; j < pes::kFingerJoints; ++j) {
    const std::string& name = pesrig::RigNodeNames()[size_t(pes::kMatchJoints + j)].gfName;
    const bool first = name.ends_with("_mata");
    const Quat want = first ? Mul(turn, left[size_t(j)]) : left[size_t(j)], &got = moved[size_t(j)];
    EXPECT_NEAR(std::fabs(want.x * got.x + want.y * got.y + want.z * got.z + want.w * got.w), 1.0f, 1e-5f) << name;
    EXPECT_FLOAT_EQ(right[size_t(j)].x, left[size_t(j)].x) << name;
    EXPECT_FLOAT_EQ(right[size_t(j)].y, -left[size_t(j)].y) << name;
  }
}

}  // namespace
