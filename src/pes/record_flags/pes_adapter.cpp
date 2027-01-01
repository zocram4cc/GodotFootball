// The question in PES's memory: stands for the translated 0x140A7C800.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "record_flags.hpp"

namespace {

using namespace pes;
using namespace pes::record_flags;

enum Register { RAX = 0, RCX = 1, RDX = 2, R8 = 8, R9 = 9 };

// (the banks, the flag, the handle, which record of the entry's run)
void AskForTheFlag(PesState& s) {
  const bool has = HasTheFlag(At<const Banks>(s.gpr[RCX]), int(uint32_t(s.gpr[RDX])), uint32_t(s.gpr[R8]), uint32_t(s.gpr[R9]));
  s.gpr[RAX] = has;
}

}  // namespace

PES_REPLACE_ANSWERS(140A7C800, AskForTheFlag, 1, {s.gpr[RCX], 8})
