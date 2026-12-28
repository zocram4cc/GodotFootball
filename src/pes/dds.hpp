// .dds textures (PES 14 to 17, and mods): BC1 to BC7 and the plain layouts, with their mip levels.
#pragma once

#include <cstdint>
#include <optional>
#include <span>
#include <string>

#include "pes/ftex.hpp"

namespace pes {

bool IsDds(std::span<const uint8_t> blob);
// In the terms an .ftex is read into (8-bit RGBA held as BGRA), so both take one path to the graphics card.
std::optional<FtexImage> ParseDds(std::span<const uint8_t> blob, std::string* error);

}  // namespace pes
