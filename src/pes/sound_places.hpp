#pragma once

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <unordered_map>

namespace pes {

// Where PES's sound trees (common/sound/config/Se/se_config.bin) have a cue heard: SE_BALL_POS, SE_BALL_BOUND_POS, SE_REFEREE_POS, by cue.
// A cue that is not in it is the crowd's, or has no place.
std::optional<std::unordered_map<std::string, std::string>> ReadSoundPlaces(std::span<const uint8_t> config, std::string* error);

}  // namespace pes
