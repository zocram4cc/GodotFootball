#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace pes {

// One lamp of a stadium's locstar_*.model (LightBillboard's locatorPath).
struct LampLocator {
  std::array<float, 3> position = {};
  std::array<float, 3> axis = {};  // the unit third axis: where the lamp shines; zero when the file leaves it out
  float scale = 0;                 // the length of the first axis
  uint32_t picture = 0;            // which quarter of the star's 2 x 2 sheet
};

// Reads such a file (PES: 0x141AB3DF0). The packs hold empty ones, 32 zero bytes, for walls without lamps: no lamps, no error.
std::optional<std::vector<LampLocator>> ParseLampLocators(std::span<const uint8_t> file, std::string* error);

}  // namespace pes
