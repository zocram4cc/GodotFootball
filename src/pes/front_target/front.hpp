// `0x142135230`: the man up front a restart is played to: our front man, or a taller one about level with him.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::front_target {

// `way` is +1 or -1, our attack along x.
inline bool IsFarBehind(float front_x, float his_x, float way) { return front_x * way - kPes.level_with > way * his_x; }

}  // namespace pes::front_target
