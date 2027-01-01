#pragma once

#include <cstdint>

namespace pes::thoughts_due {

struct Numbers {
  int32_t again = 16;  // this bit in what was due starts the round over
  // which thoughts (a bit each) fall due, at each step of the three kinds of round
  int32_t all = 31;
  int32_t slow[2] = {3, 28};
  int32_t slowest[3] = {1, 6, 24};
};

}  // namespace pes::thoughts_due
