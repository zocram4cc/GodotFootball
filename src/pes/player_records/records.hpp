// Readers of a table of 912-byte records (0x1406B17A0 to 0x1406B4E70) and of a pointer table (0x1406D9010).
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::player_records {

struct Record {
  uint8_t unknown_0[8];
  uint8_t part_count, unknown_9[3];  // of `parts`
  uint8_t other_count, unknown_D[0x100 - 0xD];  // of `others`
  const uint32_t* parts[33];  // 0x100; the first word holds flags
  const uint8_t* others[(912 - 0x208) / 8];  // 0x208
};
static_assert(sizeof(Record) == 912);

struct Table {
  const Record* records;
  const Record* spare;
};

const Record& Of(const Table& table, uint32_t number, const Numbers& n);
// Which of the special numbers, or -1.
int Special(uint32_t number, const Numbers& n);

}  // namespace pes::player_records
