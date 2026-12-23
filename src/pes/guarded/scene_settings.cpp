// What a stadium is built from (cobra::cfg::*Config, *Settings): a small builder writes the numbers and texts, the scene node of the same name reads them
// again. Both keep the object they work on at +0x10. A setter and its getter are found by the object's readable constructor and the accessors beside them.
#include "guarded.hpp"

using namespace pes::guarded;

namespace {

uint64_t Target(PesState& s) { return At<uint64_t>(s.gpr[RCX] + 0x10); }
void SetWord(PesState& s, uint64_t offset, int from = RDX) { At<uint32_t>(Target(s) + offset) = uint32_t(s.gpr[from]); }
void GetWord(PesState& s, uint64_t offset) { s.gpr[RAX] = At<uint32_t>(Target(s) + offset); }
void GetByte(PesState& s, uint64_t offset) { s.gpr[RAX] = At<uint8_t>(Target(s) + offset); }
void GetText(PesState& s, uint64_t offset) { s.gpr[RAX] = At<uint64_t>(At<uint64_t>(Target(s) + offset)); }

}  // namespace

// Turf3dConfigImpl (0x58 bytes, constructor 0x141A162A0): nine texts at +0x08 to +0x48, one byte at +0x50 (setter 0x141A16CC0) and one word, +0x54. The
// loader 0x141ED19F0 hands over one word, and SceneTurf3dNodeImpl (0x141A33A20) reads one byte and one word.
PES_GUARDED(141A16D20) { SetWord(s, 0x54); }
PES_GUARDED(141A16840) { GetWord(s, 0x54); }
PES_GUARDED(141A16820) { GetByte(s, 0x50); }
// The node takes its texts in the object's order: this one, +0x10, +0x18, +0x20 (readable), the next one, +0x40. INF for the second: +0x38, the text the
// loader sets together with +0x40.
PES_GUARDED(141A16570) { GetText(s, 0x08); }
PES_GUARDED(141A16560) { GetText(s, 0x38); }
