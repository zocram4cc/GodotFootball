// PES 0x140923A90 (asked by 0x14092A010): the copy of a record of 0x874 bytes. OPEN: what the record is.
#include <cstring>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"

namespace {

enum Register { RAX = 0, RCX = 1, RDX = 2 };
constexpr uint64_t kRecordBytes = 0x874;

// (to, from) -> to
void Copy(PesState& s) {
  std::memcpy(&pes::At<char>(s.gpr[RCX]), &pes::At<const char>(s.gpr[RDX]), kRecordBytes);
  s.gpr[RAX] = s.gpr[RCX];
}

}  // namespace

PES_REPLACE_ANSWERS(140923A90, Copy, 8, {s.gpr[RCX], kRecordBytes})
