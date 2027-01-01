#pragma once

#include <cstdint>

namespace pes::restart_deep_in_our_end {

struct Numbers {
  int state = 5, kind = 3;  // of the scene (INF)
  float inside_m = 4.f;     // m: how far short of the field's +0x18 the ball may be
};

}  // namespace pes::restart_deep_in_our_end
