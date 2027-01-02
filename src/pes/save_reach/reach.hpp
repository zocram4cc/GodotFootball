// The small questions of "can the keeper clear it" that ask nothing of the match.
#pragma once
#include <cstdint>

namespace pes::save_reach {

bool IsMotionThatNeverClears(int8_t kind);              // what he is doing bars it
bool IsMotionThatBarsTheirRun(uint8_t kind, int16_t number);  // a mate-to-be: their man's motion under which he leaves it
bool IsStrike(int event);                               // a pass, a shot

}  // namespace pes::save_reach
