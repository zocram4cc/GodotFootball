// PES's video files (.usm, CRI Sofdec 2): a run of chunks {name, u32 size, u8, u8 data offset, u16 padding, u8 channel, u16, u8 kind}, big-endian,
// the data offset counted from byte 8. "@SFV" chunks carry the picture, "@ALP" ones its transparency; of both, kind 0 is the stream itself.
#pragma once

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace pes {

struct UsmVideo {
  std::vector<uint8_t> picture, alpha;  // MPEG-1 video streams in the fades' movies; alpha is empty in a film without one
};
std::optional<UsmVideo> ParseUsm(std::span<const uint8_t> file, std::string* error);

}  // namespace pes
