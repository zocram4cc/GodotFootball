// 0x1405B6660: (record, man) -> what 0x14050EE40 answers. It gathers what that call is given about the man; nothing is decided here.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"

#define PES_FUNCTIONS(X) X(140A48A10) X(140A81AC0) X(141E532E0) X(14050EE40)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::Main;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kBelow = 0xB8;  // five registers and 0x90 bytes
constexpr uint64_t kTeamsOf = 0x3B8, kObject = 0x3C0, kAnalysisOfMatchAi = 0x18, kObjectPart = 0x148, kSomeTable = 0x254FC,
                   kMasks = 38129, kMasksOfSecond = 38133, kMen = 0x180, kEntryBytes = 116, kEntryMan = 0x20, kPerSideInt = 0x253BC,
                   kPerSideFloat = 0x254EC, kBody = 0x55C;
constexpr int kGroups = 4, kEntries = 24;

uint64_t Gather(PesState& s, uint64_t record, uint32_t man) {
  const uint64_t analysis = At<uint64_t>(At<uint64_t>(At<uint64_t>(record + kTeamsOf)) + kAnalysisOfMatchAi);
  const bool second = int32_t(man) >= 11 && int32_t(man) < 22;
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), man);
  const uint32_t asked = CallFromPesFrame<uint32_t>(s, pes_fn_140A81AC0, At<uint64_t>(record + kObject) + kObjectPart, analysis + kSomeTable);

  // The first of the side's four masks that has him.
  const uint64_t base = second ? kMasksOfSecond : kMasks;
  int group = 0;
  while (group < kGroups && !(At<uint32_t>(analysis + (base + group) * 4) >> (man & 31) & 1)) ++group;

  const uint64_t men = At<uint64_t>(Main() + kMen);
  int entry = 0;
  if (man <= 21)
    while (entry < kEntries && At<uint32_t>(men + entry * kEntryBytes + kEntryMan) != man) ++entry;
  else
    entry = kEntries;

  const uint32_t ticks = CallFromPesFrame<uint32_t>(s, pes_fn_141E532E0);
  const int side = second ? 1 : 0;
  return CallFromPesFrame<uint64_t>(s, pes_fn_14050EE40, record, man, 255, entry, kEntries, 5, body + kBody, 1, 1, uint8_t{0}, ticks >> 1,
                                    At<uint32_t>(analysis + kPerSideInt + 4 * side), asked, group, uint8_t{0}, uint8_t{0},
                                    At<float>(analysis + kPerSideFloat + 4 * side));
}

void ManOrder(PesState& s) {
  const uint64_t record = s.gpr[RCX];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] -= kBelow;
  const uint64_t answer = Gather(s, record, man);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = answer;
}

}  // namespace

PES_REPLACE_ANSWERS(1405B6660, ManOrder, 1)
