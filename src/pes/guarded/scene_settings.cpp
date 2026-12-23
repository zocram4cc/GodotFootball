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

// The audience's settings (0x198 bytes, constructor 0x141A07150). The loader 0x141ECA800 hands over its fields one after the other, and
// SceneAudienceNodeImpl (0x141A42340) reads them in the object's order. Readable getters: +0x6C, +0x74, +0x84, +0x8C, +0x90, +0xA0 (two), +0xA8 (two), +0xB8;
// readable setters: +0x90. What is left between them is where the guarded ones go; INF marks where that leaves a choice.
PES_GUARDED(141A0A970) { SetWord(s, 0x68); }  // INF: the loader's +0x68, after the pairs +0x50 to +0x5C and +0x60, +0x64; the constructor's fields end there too
PES_GUARDED(141A0B0F0) {                      // the loader's +0x50 to +0x5C, one by one; the constructor gives these four 100, 100, 1, 1
  const uint64_t stack = s.gpr[RSP];
  SetWord(s, 0x50), SetWord(s, 0x54, R8), SetWord(s, 0x58, R9);
  At<uint32_t>(Target(s) + 0x5C) = At<uint32_t>(stack + 0x28);
}
PES_GUARDED(141A0AA00) {  // eight words, the eight the node reads first; INF: in the order of the arguments
  const uint64_t stack = s.gpr[RSP], target = Target(s);
  SetWord(s, 0x6C), SetWord(s, 0x70, R8), SetWord(s, 0x74, R9);
  for (uint64_t i = 0; i < 5; ++i) At<uint32_t>(target + 0x78 + i * 4) = At<uint32_t>(stack + 0x28 + i * 8);
}
PES_GUARDED(141A0AFE0) { SetWord(s, 0x8C); }  // INF: between the setters of +0x90 and +0x94, as its getter is
PES_GUARDED(141A0AFF0) { SetWord(s, 0x94); }  // INF
PES_GUARDED(141A0A9F0) { SetWord(s, 0xB8); }  // INF: the last word without a setter
PES_GUARDED(141A0AA50) {                      // a switch and a word, which the node reads one after the other
  At<uint8_t>(Target(s) + 0xB4) = uint8_t(s.gpr[RDX]);
  SetWord(s, 0xB0, R8);
}
PES_GUARDED(141A0A980) {  // six words, by address: the three pairs the constructor sets to -1
  std::memcpy(reinterpret_cast<void*>(Target(s) + 0x98), reinterpret_cast<const void*>(s.gpr[RDX]), 6 * sizeof(uint32_t));
}
PES_GUARDED(141A08C70) { GetWord(s, 0x70); }
PES_GUARDED(141A08070) { GetWord(s, 0x78); }
PES_GUARDED(141A08C10) { GetWord(s, 0x7C + uint64_t(uint32_t(s.gpr[RDX])) * 4); }
PES_GUARDED(141A08040) { GetWord(s, 0x88); }
PES_GUARDED(141A08C60) { GetWord(s, 0x94); }
PES_GUARDED(141A07FD0) { GetWord(s, 0x98 + uint64_t(uint32_t(s.gpr[RDX])) * 4); }
PES_GUARDED(141A08060) { GetWord(s, 0xB0); }
PES_GUARDED(141A08050) { GetByte(s, 0xB4); }
PES_GUARDED(141A08C50) { GetByte(s, 0xB5); }  // INF against the next: nobody seen sets either, the constructor gives 0 and 1
PES_GUARDED(141A08CA0) { GetByte(s, 0xB6); }  // INF
PES_GUARDED(141A08C00) { s.gpr[RAX] = Target(s) + 0xF0; }  // INF: the object inside with a word 1 at +8, which 0x141A42E40 reads first

// Settings of 0x48 bytes (constructor 0x141A0E4C0), which the loader 0x141ECF5B0 fills. Readable: setters +0x20, +0x24, +0x30, +0x34 (two); getters +0x24,
// +0x28, +0x2C. The two words left are the two switches the loader hands over; which is which goes by the order of the readable ones around them (INF).
PES_GUARDED(141A0E9D0) { SetWord(s, 0x28); }
PES_GUARDED(141A0EC90) { SetWord(s, 0x2C); }
PES_GUARDED(141A0E910) { GetWord(s, 0x20); }  // the node 0x141A31C80 reads the five words in order
PES_GUARDED(141A0E920) { GetWord(s, 0x30); }
