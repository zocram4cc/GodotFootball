// The minute of the match as it is shown, by period, stoppage time held at the period's end (0x140A74DB0).
#pragma once
#include "numbers.hpp"

namespace pes::match_minute {

// `period` 0 to 7 (before, first half, half time, second, full time, first extra, its break, second extra), `played` minutes of it.
uint32_t Minute(int32_t period, uint32_t played, const Numbers& n);

}  // namespace pes::match_minute
