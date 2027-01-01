// Does a record have a flag? A handle names a bank and an entry of it; an entry is a run of records. A flag of 23 or more (or none in
// the mask) asks nothing and every record has it.
#pragma once

#include <cstddef>
#include <cstdint>

namespace pes::record_flags {

struct Record {
  uint8_t unknown_00[0x0C];
  uint32_t flags;
  uint8_t unknown_10[0x28];
};
struct Run {
  uint16_t first, count;
};
struct Bank {
  const Run* runs;
  uint64_t unknown_08;
  uint32_t count;
  uint32_t unknown_14;
  const Record* records;
};
struct Banks {
  uint64_t unknown_00;
  Bank bank[256];
};
static_assert(sizeof(Record) == 56 && sizeof(Bank) == 32 && offsetof(Banks, bank) == 8);

// handle: the entry plus one in the low half, the bank in the third byte
inline bool HasTheFlag(const Banks& banks, int flag, uint32_t handle, uint32_t record) {
  const uint32_t mask = flag < 23 ? 1u << (flag & 31) : 0u;
  const Bank& bank = banks.bank[(handle >> 16) & 0xFF];
  const uint32_t entry = (handle & 0xFFFF) - 1;
  if (bank.records == nullptr || entry >= bank.count) return false;
  const Run run = bank.runs[entry];
  if (record >= run.count) return false;
  return (bank.records[run.first + record].flags & mask) != 0 || mask == 0;
}

}  // namespace pes::record_flags
