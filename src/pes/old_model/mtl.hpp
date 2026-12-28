#pragma once

// The .mtl of PES 14 to 17 in the engine's terms: each material with the PES21 technique its shader was mapped to,
// PES21's texture roles and Fmdl's mesh flags. The table of shaders: docs/re/pes-old-model.md.

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "pes/fmdl.hpp"

namespace pes::oldmodel {

struct MtlMaterial {
  FmdlMaterial material;  // without textures: they are indices into the model's list
  std::vector<std::pair<std::string, std::string>> textures;  // role -> path as the .mtl writes it
  uint8_t alphaFlags = 0, shadowFlags = 0;                    // FmdlMesh's
};

// `text` is the unwrapped .mtl.
std::optional<std::vector<MtlMaterial>> ReadMtl(std::string_view text, std::string* error);

}  // namespace pes::oldmodel
