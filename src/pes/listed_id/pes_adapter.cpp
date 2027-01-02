// Is the number of this record one PES lists (0x140A6E290). See README.md.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"

namespace {

enum { RAX = 0, RCX = 1 };

void IsListed(PesState& s) {
  const uint16_t number = pes::At<uint16_t>(s.gpr[RCX]);
  bool listed = false;
  for (const uint16_t one : pes::listed_id::kNumbers.listed) listed |= number == one;
  s.gpr[RAX] = listed;
}

}  // namespace

PES_REPLACE_ANSWERS(140A6E290, IsListed, 1)
