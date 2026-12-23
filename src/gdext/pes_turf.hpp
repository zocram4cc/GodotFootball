#pragma once

#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/variant/packed_float32_array.hpp>
#include <vector>

#include "gdext/pes_library.hpp"

namespace godot {

// PES's 3D grass around the camera's near ground (pes/turf.hpp, shaders/pes_turf3d.gdshader).
class PesTurf : public MultiMeshInstance3D {
  GDCLASS(PesTurf, MultiMeshInstance3D)

 public:
  // Takes the pitch textures from the pitch material inside `stadium` (PesModelBuilder.build_stadium).
  Error build(const Ref<PesLibrary>& library, Node* stadium);
  // Once per rendered frame. The ball bends the blades around it.
  void update(Camera3D* camera, const Vector3& ball);

 protected:
  static void _bind_methods();

 private:
  std::vector<uint8_t> turns_;  // quarter turns of the tile on each slot of the pitch
  PackedFloat32Array buffer_;
  Vector3 lastBall_;
};

}  // namespace godot
