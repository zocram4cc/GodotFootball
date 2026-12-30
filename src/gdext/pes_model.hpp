#pragma once

#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/ref_counted.hpp>

#include "gdext/pes_library.hpp"

namespace godot {

// A copy of a model this builder made (the nodes; meshes and materials are shared).
Node3D* CopyModel(const Node3D* model);

// Static PES models (ball, goals, corner flags, stadium scenes, pitch): every
// .fmdl of a pack, or only `member`, as MeshInstance3Ds in Fox space with
// their techniques' shaders.
class PesModelBuilder : public RefCounted {
  GDCLASS(PesModelBuilder, RefCounted)

 public:
  Node3D* build_model(const Ref<PesLibrary>& library, const String& fpk_path, const String& member,
                      const PackedStringArray& bones = PackedStringArray()) const;
  // What a scene moves by a skeleton: the pack's models under a Skeleton3D "Pose" whose bones are those of the .ask `skeleton_path`, for
  // PesMatch.pose_scene_object. Null when a file is missing.
  Node3D* build_moved(const Ref<PesLibrary>& library, const String& fpk_path, const String& skeleton_path) const;
  // One stadium as PES places it: every model of its scene, its pitch, both
  // goals with their nets, and the corner flags, each built with build_model
  // under a Node3D carrying the fox2 transform. `weather` (0 fine, 1 rain, 2
  // snow) picks the weather-only layers. Null when the install has no such
  // stadium.
  Node3D* build_stadium(const Ref<PesLibrary>& library, int stadium_id, int weather, bool night, int home_team) const;
  void know_shader(const Ref<Shader>& shader) const;  // gdext/pes_texture.hpp KnowShader, for a script
  bool has_own_light(Node* stadium) const;  // it brings precomputed light (docs/re/pes-re-stadium-light.md)
  bool light_stadium(Node* stadium, const PackedByteArray& file) const;

 protected:
  static void _bind_methods();
};

}  // namespace godot
