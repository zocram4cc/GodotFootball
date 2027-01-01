// The numbers of the man up front a restart is played to, to read and to tune. PES's own.
#pragma once

namespace pes::front_target {

struct Numbers {
  float level_with = 5;  // m behind the front man within which another counts
  float centimetres = 100;
};

inline constexpr Numbers kPes{};

}  // namespace pes::front_target
