#pragma once

// The .model container of PES 14 to 17 as it is stored: every offset resolved, nothing converted.
// Layout: docs/re/pes-old-model.md.

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "pes/types.hpp"

namespace pes::oldmodel {

using Matrix34 = std::array<float, 12>;  // row-major 3x4: rotation | translation

struct Bone {
  std::string name;
  Matrix34 inverseBind{};
};

struct Mesh {
  int material = 0;            // index into ModelFile::materials
  std::vector<int> boneGroup;  // local joint index -> index into ModelFile::bones; empty on an unskinned mesh
  std::vector<Vec3> pos, nrm;
  std::vector<Vec3> tangent, bitangent;  // vertex fields 15 and 16
  std::vector<Vec2> uv0, uv1, uv2;
  std::vector<std::array<uint16_t, 4>> joints;
  std::vector<Vec4> weights;      // as stored; a mesh with indices and no weights binds its first joint fully
  std::vector<uint32_t> indices;  // the nearest level of detail, in the file's winding
};

struct ModelFile {
  std::vector<Bone> bones;
  std::vector<std::string> materials;
  std::vector<Mesh> meshes;
};

// `data` is the unwrapped .model.
std::optional<ModelFile> ReadModelFile(std::span<const uint8_t> data, std::string* error);

}  // namespace pes::oldmodel
