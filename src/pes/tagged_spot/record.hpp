// The 28-byte tagged record of a spot, and the object that holds thirteen (0x140698910 to 0x140698C30).
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::tagged_spot {

struct Record {
  int32_t kind;
  uint8_t spot[8];  // two words 0x14063C660 fills from the caller's
  float first, second, third, fourth;
};
static_assert(sizeof(Record) == 0x1C);

void Empty(Record& record, const Numbers& n);  // 0x140698910
// The place PES's zero stands in when the record is not a paced one (0x140698930).
uint64_t SpotOf(const Record& record, uint64_t address, uint64_t none, const Numbers& n);
// The values after the spot; the spot itself is 0x14063C660's.
void SetFull(Record& record, float first, float second, float third, float fourth);  // 0x140698B80
void SetPaced(Record& record, float first, float second);                            // 0x140698BE0

}  // namespace pes::tagged_spot
