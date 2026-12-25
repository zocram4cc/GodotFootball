#include "gdext/pes_shadow_body.hpp"

#include <cmath>

#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/mesh.hpp>

namespace godot {
namespace {

constexpr float CELL_M = 0.03f;  // finer than the blur of the shadow shows
constexpr int INFLUENCES = 4;

// The vertices in one cell that hang on one bone become one.
uint64_t CellOf(const Vector3& place, int bone) {
  constexpr int AXIS_BITS = 18;
  constexpr int64_t MIDDLE = int64_t(1) << (AXIS_BITS - 1), MASK = (int64_t(1) << AXIS_BITS) - 1;
  uint64_t cell = uint64_t(bone);
  for (int axis = 0; axis < 3; ++axis) cell = (cell << AXIS_BITS) | uint64_t((int64_t(std::floor(place[axis] / CELL_M)) + MIDDLE) & MASK);
  return cell;
}

}  // namespace

ShadowBody::Part& ShadowBody::PartOf(const Ref<Skin>& skin) {
  for (Part& part : parts_)
    if (part.skin == skin) return part;
  parts_.push_back({});
  parts_.back().skin = skin;
  return parts_.back();
}

void ShadowBody::Add(const Array& surface, const Ref<Skin>& skin) {
  const PackedVector3Array places = surface[Mesh::ARRAY_VERTEX], normals = surface[Mesh::ARRAY_NORMAL];
  const PackedInt32Array bones = surface[Mesh::ARRAY_BONES], corners = surface[Mesh::ARRAY_INDEX];
  const PackedFloat32Array weights = surface[Mesh::ARRAY_WEIGHTS];
  if (bones.size() != places.size() * INFLUENCES || weights.size() != bones.size()) return;
  Part& part = PartOf(skin);
  std::vector<int32_t> kept(size_t(places.size()), 0);
  for (int64_t i = 0; i < places.size(); ++i) {
    const auto [cell, fresh] = part.cells.try_emplace(CellOf(places[i], bones[i * INFLUENCES]), int32_t(part.places.size()));
    kept[size_t(i)] = cell->second;
    if (!fresh) continue;
    part.places.push_back(places[i]);
    part.normals.push_back(i < normals.size() ? normals[i] : Vector3(0, 1, 0));
    for (int k = 0; k < INFLUENCES; ++k) {
      part.bones.push_back(bones[i * INFLUENCES + k]);
      part.weights.push_back(weights[i * INFLUENCES + k]);
    }
  }
  for (int64_t i = 0; i + 2 < corners.size(); i += 3) {
    const int32_t a = kept[size_t(corners[i])], b = kept[size_t(corners[i + 1])], c = kept[size_t(corners[i + 2])];
    if (a == b || b == c || c == a) continue;
    part.corners.push_back(a);
    part.corners.push_back(b);
    part.corners.push_back(c);
  }
}

Array ShadowBody::Bodies() const {
  Array bodies;
  for (const Part& part : parts_) {
    if (part.corners.is_empty()) continue;
    Array surface;
    surface.resize(Mesh::ARRAY_MAX);
    surface[Mesh::ARRAY_VERTEX] = part.places;
    surface[Mesh::ARRAY_NORMAL] = part.normals;
    surface[Mesh::ARRAY_BONES] = part.bones;
    surface[Mesh::ARRAY_WEIGHTS] = part.weights;
    surface[Mesh::ARRAY_INDEX] = part.corners;
    Ref<ArrayMesh> mesh;
    mesh.instantiate();
    mesh->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, surface);
    bodies.push_back(Array::make(mesh, part.skin));
  }
  return bodies;
}

}  // namespace godot
