// Two makers of small objects that PES's copy protection has moved into its own section and rewritten there. PES2021.exe does not hold their
// instructions as they run, so they are written here from what they leave behind for their callers in the open code
// (docs/ports/pes-port-ExeDirect-handover.md). Each gets the object's place in rcx, fills it and answers with it.
#include "../pes_call.hpp"
#include "../pes_replace.hpp"

namespace {

enum { RAX = 0, RCX = 1 };
constexpr uint64_t kObjectBytes = 0x28;

// 0x143EFF170, called through 0x140456070 by 0x1404248F0 for a block of 0x28 bytes it has just taken: everything empty. The bytes between
// the fields are left as they were.
struct Held {
  uint64_t first, second;
  uint8_t flag;
  uint8_t unused[3];
  uint32_t count;
  uint64_t third;
  uint32_t last;
};
void MakeHeld(PesState& s) {
  Held& held = pes::At<Held>(s.gpr[RCX]);
  held.first = held.second = held.third = 0;
  held.flag = 0;
  held.count = held.last = 0;
  s.gpr[RAX] = s.gpr[RCX];
}

// 0x14412DD20, called through 0x140A131F0 by 0x140A0C580 for its member at +0x1B0: PES's table of the class, seven numbers that say "none",
// and nothing counted.
constexpr uint64_t kSevenTable = 0x1426407F0;
constexpr uint32_t kNone = 0xFF;
struct Seven {
  uint64_t table;
  uint32_t numbers[7];
  uint32_t count;
};
void MakeSeven(PesState& s) {
  Seven& seven = pes::At<Seven>(s.gpr[RCX]);
  seven.table = kSevenTable;
  for (uint32_t& number : seven.numbers) number = kNone;
  seven.count = 0;
  s.gpr[RAX] = s.gpr[RCX];
}

}  // namespace

PES_REPLACE_ANSWERS(143EFF170, MakeHeld, 8, {s.gpr[RCX], kObjectBytes})
PES_REPLACE_ANSWERS(14412DD20, MakeSeven, 8, {s.gpr[RCX], kObjectBytes})
