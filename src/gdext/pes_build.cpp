#include "gdext/pes_build.hpp"

#include <algorithm>
#include <vector>

#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/skin.hpp>
#include <godot_cpp/variant/typed_array.hpp>

namespace godot {
namespace {

constexpr const char* AUTHORED_BINDS = "authored_binds";  // on a skin: its binds before any man's build

// The bone's own axes (body.skl) in the pose the skeleton rests in.
Basis BoneAxes(const pesrig::RigBone& bone) {
  const auto& r = bone.renderGlobalRot;
  const Basis rendered(r[0], r[1], r[2], r[3], r[4], r[5], r[6], r[7], r[8]);
  return Basis(Quaternion(bone.align.x, bone.align.y, bone.align.z, bone.align.w)) * rendered;
}

Basis BuildOfJoint(const pesrig::Rig& rig, const pes::MatchMan& man, int joint) {
  Vector3 stretch(1, 1, 1);
  if (joint < pes::kMatchJoints) stretch = Vector3(man.stretch[joint][0], man.stretch[joint][1], man.stretch[joint][2]);
  const Basis axes = BoneAxes(rig.bones[size_t(joint)]);
  return axes * Basis::from_scale(stretch * man.size) * axes.inverse();
}

std::vector<Ref<Skin>> SkinsOf(const Skeleton3D* skeleton) {
  std::vector<Ref<Skin>> skins;
  for (int i = 0; i < skeleton->get_child_count(); ++i) {
    const auto* mesh = Object::cast_to<MeshInstance3D>(skeleton->get_child(i));
    if (mesh && mesh->get_skin().is_valid() && std::find(skins.begin(), skins.end(), mesh->get_skin()) == skins.end()) skins.push_back(mesh->get_skin());
  }
  return skins;
}

}  // namespace

void BuildMan(Skeleton3D* skeleton, const pesrig::Rig& rig, const pes::MatchMan& man) {
  const int joints = std::min(skeleton->get_bone_count(), int(rig.bones.size()));
  std::vector<Basis> builds;
  for (int j = 0; j < joints; ++j) builds.push_back(BuildOfJoint(rig, man, j));
  for (const Ref<Skin>& skin : SkinsOf(skeleton)) {
    if (!skin->has_meta(AUTHORED_BINDS)) {
      TypedArray<Transform3D> binds;
      for (int b = 0; b < skin->get_bind_count(); ++b) binds.push_back(skin->get_bind_pose(b));
      skin->set_meta(AUTHORED_BINDS, binds);
    }
    const TypedArray<Transform3D> authored = skin->get_meta(AUTHORED_BINDS);
    for (int b = 0; b < skin->get_bind_count(); ++b)
      if (const int joint = skin->get_bind_bone(b); joint >= 0 && joint < joints)
        skin->set_bind_pose(b, Transform3D(builds[size_t(joint)]) * Transform3D(authored[b]));
  }
  for (int j = pes::kMatchJoints; j < joints; ++j) skeleton->set_bone_pose_position(j, skeleton->get_bone_rest(j).origin * man.size);  // the fingers' places on the hand
}

}  // namespace godot
