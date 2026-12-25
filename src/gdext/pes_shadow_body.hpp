// A character's body as its shadow on the grass needs it: one mesh for each skin, its details left out.
#pragma once
#include <cstdint>
#include <unordered_map>
#include <vector>

#include <godot_cpp/classes/skin.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/packed_float32_array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/packed_vector3_array.hpp>

namespace godot {

class ShadowBody {
 public:
  void Add(const Array& surface, const Ref<Skin>& skin);  // a surface's arrays, with bones and weights
  Array Bodies() const;                                   // of [ArrayMesh, Skin]

 private:
  struct Part {
    Ref<Skin> skin;
    PackedVector3Array places, normals;
    PackedInt32Array bones, corners;
    PackedFloat32Array weights;
    std::unordered_map<uint64_t, int32_t> cells;
  };
  Part& PartOf(const Ref<Skin>& skin);
  std::vector<Part> parts_;
};

}  // namespace godot
