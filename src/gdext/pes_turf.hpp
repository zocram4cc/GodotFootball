#pragma once

#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/variant/packed_float32_array.hpp>
#include <array>
#include <vector>

#include "gdext/pes_library.hpp"
#include "pes/turf.hpp"

namespace godot {

// PES's 3D grass around the camera's near ground (pes/turf.hpp, shaders/pes_turf3d.gdshader). This node draws the tiles
// of the nearest band, a child for each farther one.
class PesTurf : public MultiMeshInstance3D {
  GDCLASS(PesTurf, MultiMeshInstance3D)

 public:
  // Takes the pitch textures from the pitch material inside `stadium` (PesModelBuilder.build_stadium).
  Error build(const Ref<PesLibrary>& library, Node* stadium);
  // Once per rendered frame. The ball bends the blades around it.
  void update(Camera3D* camera, const Vector3& ball);
  // How many tiles the last update drew, in all bands.
  int tiles() const;

 protected:
  static void _bind_methods();

 private:
  struct Band {
    MultiMeshInstance3D* node = nullptr;  // this node or a child of it
    PackedFloat32Array buffer;            // room for as many tiles as the band can ever hold
  };
  std::vector<uint8_t> turns_;  // quarter turns of the tile on each slot of the pitch
  std::array<Band, pes::TURF_BAND_FROM_M.size()> bands_;
  Vector3 lastBall_;
};

}  // namespace godot
