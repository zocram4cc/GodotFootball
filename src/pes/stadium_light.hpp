#pragma once

// The precomputed light 20 of PES's stadiums bring along (docs/re/pes-re-stadium-light.md): which point of which model takes its light where
// on the light texture. The texture itself is worked out by PES's solver from the sun and the sky of the match.

#include <cstdint>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "pes/types.hpp"
#include "pes/vfs.hpp"

namespace pes {

struct StadiumLight {
  // By the "guid" of the model in the stadium's fox2: a place for each vertex, through all its meshes in order.
  std::map<std::string, std::vector<Vec2>> places;
  int width = 0, height = 0;     // of the light texture
  std::vector<uint8_t> normals;  // RGBA8 of that size: the surface's normal in the world, v / 255 * 2 - 1
};

std::optional<std::map<std::string, std::vector<Vec2>>> ParseLightPlaces(std::span<const uint8_t> puv, std::string* error);
std::optional<StadiumLight> LoadStadiumLight(const PesVfs& vfs, int stadium_id);  // none: the stadium has no such light

}  // namespace pes
