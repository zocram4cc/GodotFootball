// Which line of the team each role belongs to, as PES 2021 counts them (0x14063FA70).
#pragma once
#include <cstdint>

namespace pes::line_count {

struct Numbers {
  int first_midfield = 3, last_midfield = 6;  // roles (0 the goalkeeper)
  int first_forward = 7, last_forward = 9;
};
inline constexpr Numbers kPes{};
enum class Line : int32_t { kBack = 0, kMidfield = 1, kForward = 2 };

}  // namespace pes::line_count
