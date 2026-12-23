// What a stadium is built from (cobra::cfg::*Config, *Settings): a small builder writes the numbers and texts, the scene node of the same name reads them
// again. Both keep the object they work on at +0x10. A setter and its getter are found by the object's readable constructor and the accessors beside them.
#include "../translated/pes_dispatch.hpp"
#include "guarded.hpp"

using namespace pes::guarded;

namespace {

uint64_t Target(PesState& s) { return At<uint64_t>(s.gpr[RCX] + 0x10); }
void SetWord(PesState& s, uint64_t offset, int from = RDX) { At<uint32_t>(Target(s) + offset) = uint32_t(s.gpr[from]); }
void GetWord(PesState& s, uint64_t offset) { s.gpr[RAX] = At<uint32_t>(Target(s) + offset); }
void GetByte(PesState& s, uint64_t offset) { s.gpr[RAX] = At<uint8_t>(Target(s) + offset); }
void GetText(PesState& s, uint64_t offset) { s.gpr[RAX] = At<uint64_t>(At<uint64_t>(Target(s) + offset)); }

// What a method of `object`, the `slot`th of its table, returns.
uint64_t CallMethod(PesState& s, uint64_t object, uint64_t slot) {
  constexpr uint64_t kReturnAndShadow = 8 + 0x20;
  const PesDispatch method = pes_dispatch_lookup(At<uint64_t>(At<uint64_t>(object) + slot * 8));
  s.gpr[RSP] -= kReturnAndShadow;
  s.gpr[RCX] = object;
  method.fn(s);
  s.gpr[RSP] += kReturnAndShadow;
  return s.gpr[RAX];
}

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
PES_GUARDED(141A0A9E0) { SetWord(s, 0x60), SetWord(s, 0x64, R8); }  // INF: the loader's +0x60 and +0x64, between the two setters beside it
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
// GoalnetConfigImpl: how many bytes its readable writer 0x141A0E720 writes: 0x48 bytes, then for each entry of the list at +0x08 (0x10 bytes each) a
// place of 8 bytes and what the entry itself says it writes (second entry of its table, as the writer asks), then the text at +0x40 with its end.
PES_GUARDED(141A0E880) {
  constexpr uint64_t kHeaderBytes = 0x48, kEntryBytes = 0x10, kPlaceBytes = 8;
  const uint64_t net = s.gpr[RCX], first = At<uint64_t>(net + 0x08), end = At<uint64_t>(net + 0x10);
  uint64_t bytes = kHeaderBytes;
  for (uint64_t entry = first; entry != end; entry += kEntryBytes) bytes += kPlaceBytes + uint32_t(CallMethod(s, entry, 1));
  s.gpr[RAX] = bytes + At<uint64_t>(At<uint64_t>(net + 0x40) + 8) + 1;
}
// A pair's switch, in what the builder 0x1419E8A20 makes: a word at +8 of the 0x10 bytes it keeps at its own +0x18.
PES_GUARDED(1419E8D00) { At<uint32_t>(At<uint64_t>(s.gpr[RCX] + 0x18) + 8) = uint32_t(s.gpr[RDX]); }

// StadiumPropConfigImpl (0xB0 bytes, constructor 0x141A10030): four words, then lists of three pointers from +0x18 on, a text at +0x90, one more list.
// INF: the words in the order of the arguments, the lone one last.
PES_GUARDED(141A13BD0) { SetWord(s, 0x08), SetWord(s, 0x0C, R8), SetWord(s, 0x10, R9); }
PES_GUARDED(141A12D60) { SetWord(s, 0x14); }

// draw::load::Data<...>: its load state. Readable for the other classes (0x141E98E50, 0x141E98E20): the third entry of the table sets bit 0 and clears bit
// 1, the fourth returns bit 0, the fifth sets bit 1 and clears bit 0. Where the word is, each class's readable second entry shows ("nothing yet").
namespace {
void SetLoaded(PesState& s, uint64_t offset) {
  uint32_t& state = At<uint32_t>(s.gpr[RCX] + offset);
  state = (state & ~2u) | 1u;
}
void IsLoaded(PesState& s, uint64_t offset) { s.gpr[RAX] = At<uint8_t>(s.gpr[RCX] + offset) & 1; }
constexpr uint64_t kGoalnetState = 0x78, kAudienceState = 0xD0, kBillState = 0x110;  // 0x141E94660, 0x141E94620, 0x141E94640
}  // namespace
PES_GUARDED(141E98DF0) { SetLoaded(s, kAudienceState); }
PES_GUARDED(141E94560) { IsLoaded(s, kAudienceState); }
PES_GUARDED(141E945B0) { IsLoaded(s, kGoalnetState); }
PES_GUARDED(141E98E10) { SetLoaded(s, kBillState); }
PES_GUARDED(141E94590) { IsLoaded(s, kBillState); }
PES_GUARDED(141E98CA0) {
  uint32_t& state = At<uint32_t>(s.gpr[RCX] + kBillState);
  state = (state & ~1u) | 2u;
}

// CornerFlagConfigImpl: two lists of pointers (+0x08, +0x20) to entries with a number at +8 and a text at +0x10. How they are written follows from the
// readable reader 0x141A0DFF0: 0x20 bytes with each list's count and the distance of its places; places of 0x10 bytes with the number and the distance of
// the text (0x141A0E0A0 and 0x141A0DEA0 take them); the texts with their ends.
namespace {

constexpr uint64_t kFlagLists[] = {0x08, 0x20}, kFlagHeaderBytes = 0x20, kFlagPlaceBytes = 0x10;

template <typename Visit>
void EachFlagEntry(uint64_t flags, uint64_t list, Visit visit) {
  for (uint64_t at = At<uint64_t>(flags + list); at != At<uint64_t>(flags + list + 8); at += 8) visit(At<uint64_t>(at));
}

struct Text {
  uint64_t at, bytes;  // with its end
  explicit Text(uint64_t entry) : at(At<uint64_t>(At<uint64_t>(entry + 0x10))), bytes(At<uint64_t>(At<uint64_t>(entry + 0x10) + 8) + 1) {}
};

}  // namespace

PES_GUARDED(141A0DC10) {
  uint64_t bytes = kFlagHeaderBytes;
  for (const uint64_t list : kFlagLists) EachFlagEntry(s.gpr[RCX], list, [&](uint64_t entry) { bytes += kFlagPlaceBytes + Text(entry).bytes; });
  s.gpr[RAX] = bytes;
}
PES_GUARDED(141A0DA60) {
  const uint64_t flags = s.gpr[RCX], out = s.gpr[RDX];
  uint64_t header = out, place = out + kFlagHeaderBytes, text_out = place;
  for (const uint64_t list : kFlagLists) text_out += (At<uint64_t>(flags + list + 8) - At<uint64_t>(flags + list)) / 8 * kFlagPlaceBytes;
  for (const uint64_t list : kFlagLists) {
    At<uint32_t>(header) = uint32_t((At<uint64_t>(flags + list + 8) - At<uint64_t>(flags + list)) / 8);
    At<uint64_t>(header + 8) = place - out;
    EachFlagEntry(flags, list, [&](uint64_t entry) {
      const Text text(entry);
      At<uint32_t>(place) = At<uint32_t>(entry + 8);
      At<uint64_t>(place + 8) = text_out - out;
      std::memcpy(reinterpret_cast<void*>(text_out), reinterpret_cast<const void*>(text.at), text.bytes);
      place += kFlagPlaceBytes, text_out += text.bytes;
    });
    header += 0x10;
  }
}
