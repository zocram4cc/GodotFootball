// The keeper's record of a save as it is before anything is known (0x14058F0F0): (the record). All zero but these.
#include <cstdint>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"

namespace {

using pes::At;

enum { RCX = 1 };

void BlankTheRecord(PesState& s) {
  const uint64_t record = s.gpr[RCX];
  std::memset(&At<uint8_t>(record), 0, pes::blank_save_record::kBytes);
  At<uint32_t>(record + 0x04) = 4;
  At<uint64_t>(record + 0x08) = 255;
  At<uint32_t>(record + 0x14) = 0x20000;
  At<float>(record + 0x24) = -1.f;
  At<float>(record + 0x30) = -1.f;
  At<uint16_t>(record + 0x38) = 0x300;
  At<uint32_t>(record + 0x44) = 5;
  At<uint32_t>(record + 0x48) = 2;
  At<uint32_t>(record + 0x4C) = 151;
  At<uint64_t>(record + 0x58) = 9;
  At<uint16_t>(record + 0x78) = 1;
}

}  // namespace

PES_REPLACE(14058F0F0, BlankTheRecord, {s.gpr[RCX], pes::blank_save_record::kBytes})
