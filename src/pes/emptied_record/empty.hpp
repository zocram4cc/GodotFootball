// Builds an empty record (0x1405B8C50): zero fields, and two small arrays set up by PES's own array builder.
#pragma once

#include <cstdint>

#include "numbers.hpp"

namespace pes::emptied_record {

class Asks {
 public:
  virtual void Zero(uint64_t at, int bytes) = 0;
  virtual void BuildArray(uint64_t at) = 0;  // 0x14159EFF8
};

void Empty(Asks& ask, const Numbers& numbers);

}  // namespace pes::emptied_record
