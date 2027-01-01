// The record of a way PES's 0x140A760E0 measures: where in it the next point and the count are, and its points.
#pragma once
#include <cstdint>

namespace pes::path_length {

inline constexpr uint64_t kNext = 0x03, kCount = 0x04, kPoints = 0x18, kPointBytes = 12;

}  // namespace pes::path_length
