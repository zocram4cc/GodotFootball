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

// What is copied of the larger record that begins with three of those (0x140923690, asked by 0x1409F4DB0): from, up to. The gaps are padding.
constexpr struct { uint64_t from, to; } kThreeAndMore[] = {{0, 0x1961}, {0x1964, 0x199D}, {0x19A0, 0x19AE}, {0x19B0, 0x19BA}};

// (to, from) -> to
void CopyThree(PesState& s) {
  for (const auto& part : kThreeAndMore)
    std::memcpy(&pes::At<char>(s.gpr[RCX] + part.from), &pes::At<const char>(s.gpr[RDX] + part.from), part.to - part.from);
  s.gpr[RAX] = s.gpr[RCX];
}

}  // namespace

PES_REPLACE_ANSWERS(140923A90, Copy, 8, {s.gpr[RCX], kRecordBytes})
PES_REPLACE_ANSWERS(140923690, CopyThree, 8, {s.gpr[RCX], 0x19BA})
