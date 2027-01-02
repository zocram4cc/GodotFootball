#include "rules.hpp"

#include <cmath>

namespace pes::meet_code {

static float Wrapped(float deg) {
  if (deg < 0.0f) return deg + 360.0f;
  return deg >= 360.0f ? deg - 360.0f : deg;
}

bool Against(float ball_deg, float man_deg) {
  float turn = ball_deg - Wrapped(Wrapped(man_deg + 180.0f));
  if (std::fabs(turn) > 180.0f) turn -= (turn < 0.0f ? -1.0f : 1.0f) * 360.0f;
  return std::fabs(turn) > kNumbers.against_deg;
}

uint32_t BitsOfKind(int32_t kind) {
  switch (kind) {
    case 18:
    case 22:
    case 24: return 16;
    case 21: return 32;
    case 25: return 8;
    default: return 0;
  }
}

uint32_t BitsOfState(uint32_t code, uint8_t state) {
  if (uint8_t(state - 3) > 1) return code;
  return code | ((code & 1) ? 8 : 32);
}

}  // namespace pes::meet_code
