#pragma once

// The teams in the decrypted data block of an EDIT save. OpenSave calls it; tests give it 4cc-studio's sample blocks, which come
// without their container.

#include "pes/saves/team.hpp"

namespace pes::saves {

std::optional<std::vector<Team>> TeamsFromData(int version, std::span<const uint8_t> data, std::string* error);

}  // namespace pes::saves
