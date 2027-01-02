// Empties an object with its 25 slots (0x14210E5F0): fields to their start values, its parts reset, each slot's object told to end and handed back.
#pragma once

#include <cstdint>

#include "numbers.hpp"

namespace pes::slots_reset {

class Asks {
 public:
  virtual void SetByte(uint64_t at, uint8_t value) = 0;
  virtual void SetHalf(uint64_t at, uint16_t value) = 0;
  virtual void SetWord(uint64_t at, uint32_t value) = 0;
  virtual void SetLong(uint64_t at, uint64_t value) = 0;
  virtual void ResetParts() = 0;
  virtual void EndSlot(int slot) = 0;  // 0x1421105B0, its object's second method, 0x14211F010
};

void Reset(Asks& ask, const Numbers& numbers);

}  // namespace pes::slots_reset
