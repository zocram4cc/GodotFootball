// A record of PES's set blank (0x140581A40); what it is for is OPEN. There is no rule to keep apart from PES's memory.
#include <cstdint>
#include <cstring>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"

void pes_fn_14058F0F0(PesState& s);  // (the record) -> the rest of it

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RSP = 4 };
constexpr uint64_t kFrame = 0x28;  // PES's stack below its caller's

struct Part {
  uint16_t from, to;  // bytes of the record set to nought, from to before to
};
constexpr Part kBlank[] = {{0x20, 0x38}, {0x5C, 0x78}, {0x7C, 0xC1}, {0xC4, 0xD4}, {0xF0, 0x108}, {0x110, 0x130}};
constexpr uint64_t kOne = 0x78;  // a word set to one

void Blank(PesState& s) {
  const uint64_t entry = s.gpr[RSP], record = s.gpr[RCX];
  for (const Part& part : kBlank) std::memset(&At<uint8_t>(record + part.from), 0, part.to - part.from);
  At<uint16_t>(record + kOne) = 1;
  s.gpr[RSP] = entry - kFrame;
  CallFromPesFrame<void>(s, pes_fn_14058F0F0, record);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = record;
}

}  // namespace

PES_REPLACE_ANSWERS(140581A40, Blank, 8, {s.gpr[RCX], 0x130})
