#include "reach.hpp"

namespace pes::save_reach {

bool IsMotionThatNeverClears(int8_t kind) { return kind == 8 || kind == 61 || kind == 69; }  // OPEN which motions

bool IsMotionThatBarsTheirRun(uint8_t kind, int16_t number) {  // OPEN which
  return kind == 18 && (number == 26 || number == 91 || number == 92 || number == 127 || number == 128);
}

bool IsStrike(int event) { return (event >= 1 && event <= 3) || event == 16; }

}  // namespace pes::save_reach
