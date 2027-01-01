// Between PES's match and record.hpp: 0x140A74F00 (the record) answers the record.
#include <cstdint>

#include "../pes_replace.hpp"
#include "record.hpp"

namespace {

enum { RAX = 0, RCX = 1 };

void ClearReplaced(PesState& s) {
  const uint64_t record = s.gpr[RCX];
  pes::chance_record::Clear(reinterpret_cast<uint8_t*>(record));
  s.gpr[RAX] = record;
}

}  // namespace

PES_REPLACE_ANSWERS(140A74F00, ClearReplaced, 8, {s.gpr[RCX], 0x554})
