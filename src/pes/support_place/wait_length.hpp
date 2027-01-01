// How long to wait, in frames, by a kind (2, 5 or 3) and a number of 0 to 6 of the record (0x142110AC0 asks; what it times is OPEN). PES's two tables are in
// sixtieths of a second.
#pragma once
#include <algorithm>
#include <cstdint>

namespace pes::support_place {

inline int WaitStep(int number) { return std::clamp(number, 0, 6); }
inline uint32_t WaitFrames(uint32_t sixtieths, uint32_t frames_per_second) {
  return uint32_t(int64_t(float(frames_per_second) * (float(sixtieths) / 60.0f)));
}

}  // namespace pes::support_place
