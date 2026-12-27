// Nothing here changes a match: the builders run when a stadium is loaded, but the scene nodes that read the numbers back draw PES's own picture and are not
// in this program. An INF below could only show in that picture.
//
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
//
// Two words, then four, then one, by what they are: the constructor gives +0x50 and +0x54 100 and the next four 1, and in the captured match the loader's
// pair is {100, 100}, its four are {6, 6, 6, 6}, its last is 1. INF: the order within the pair and within the four.
PES_GUARDED(141A0A9E0) { SetWord(s, 0x50), SetWord(s, 0x54, R8); }
PES_GUARDED(141A0B0F0) {
  const uint64_t stack = s.gpr[RSP];
  SetWord(s, 0x58), SetWord(s, 0x5C, R8), SetWord(s, 0x60, R9);
  At<uint32_t>(Target(s) + 0x64) = At<uint32_t>(stack + 0x28);
}
PES_GUARDED(141A0A970) { SetWord(s, 0x68); }
PES_GUARDED(141A0AA00) {  // eight words, the eight the node reads first. The last is the loader's 2, which PES's own node has from +0x88. INF: the order of the
  // other seven, all 0 there
  const uint64_t stack = s.gpr[RSP], target = Target(s);
  SetWord(s, 0x6C), SetWord(s, 0x70, R8), SetWord(s, 0x74, R9);
  for (uint64_t i = 0; i < 5; ++i) At<uint32_t>(target + 0x78 + i * 4) = At<uint32_t>(stack + 0x28 + i * 8);
}
PES_GUARDED(141A0AFE0) { SetWord(s, 0x8C); }  // the loader gives it 0x21, which PES's own node does not have: a word it does not read, +0x8C or (INF) +0xB8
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
// Two switches nobody sets: the constructor's 0 at +0xB5 and 1 at +0xB6. PES's own node has 1 from the first of these questions and 0 from the second.
PES_GUARDED(141A08C50) { GetByte(s, 0xB6); }
PES_GUARDED(141A08CA0) { GetByte(s, 0xB5); }
// The object inside that the readable setter 0x141A0AFC0 copies to +0xF0: 0x141A42E40 reads the same number at +8 and the same lists of it.
PES_GUARDED(141A08C00) { s.gpr[RAX] = Target(s) + 0xF0; }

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

// draw::load::Data<...>: two bits. Readable for the other classes (0x141E98E50, 0x141E98CE0, 0x141E98E20): the third entry of the table sets bit 0 ("it may
// be taken down": the fourth, in stadium.cpp) and clears bit 1, the fifth the other way round. Where the word is shows each class's readable second entry.
namespace {
void SetMayGo(PesState& s, uint64_t offset) {
  uint32_t& state = At<uint32_t>(s.gpr[RCX] + offset);
  state = (state & ~2u) | 1u;
}
constexpr uint64_t kAudienceState = 0xD0, kBillState = 0x110;  // 0x141E94620, 0x141E94640
}  // namespace
PES_GUARDED(141E98DF0) { SetMayGo(s, kAudienceState); }
PES_GUARDED(141E98E10) { SetMayGo(s, kBillState); }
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

// BillConfigImpl (the advertising boards, 0x100 bytes, constructor 0x141A0B7E0): how many bytes its writer 0x15B131AB0 writes, which runs: 0xA0 bytes, for
// each entry of the list at +0x98 (0x18 bytes, its text at +0x10) a place of 0x10 bytes and the text; then one, two and one places of 8 bytes, each group
// followed by its texts (+0x08; +0x10 and +0x18; +0x00), an empty one left out; last the text at +0x28.
PES_GUARDED(141A0C290) {
  constexpr uint64_t kHeaderBytes = 0xA0, kPlaces = 4, kListEntryBytes = 0x18;
  const uint64_t boards = s.gpr[RCX];
  const auto length = [](uint64_t text) { return At<uint64_t>(At<uint64_t>(text) + 8); };
  uint64_t bytes = kHeaderBytes + kPlaces * 8;
  for (uint64_t entry = At<uint64_t>(boards + 0x98); entry != At<uint64_t>(boards + 0xA0); entry += kListEntryBytes) bytes += 0x10 + length(entry + 0x10) + 1;
  for (const uint64_t text : {0x08, 0x10, 0x18, 0x00})
    if (const uint64_t n = length(boards + text)) bytes += n + 1;
  s.gpr[RAX] = bytes + length(boards + 0x28) + 1;
}
// The boards' images in memory (+0xC8: three sizes at +0xD0, three blocks at +0xE0, as 0x141A0CAB0 fills them), handed out by address: block, size, block,
// size, block, size; the third counts words of 8 bytes. 0x1419F7200 copies them behind the settings when there are any.
PES_GUARDED(141A0BEA0) {
  const uint64_t boards = s.gpr[RCX], stack = s.gpr[RSP];
  const uint64_t to[3][2] = {{s.gpr[RDX], s.gpr[R8]}, {s.gpr[R9], At<uint64_t>(stack + 0x28)}, {At<uint64_t>(stack + 0x30), At<uint64_t>(stack + 0x38)}};
  uint32_t any = 0;
  for (uint64_t i = 0; i < 3; ++i) {
    At<uint64_t>(to[i][0]) = At<uint64_t>(boards + 0xE0 + i * 8);
    any |= At<uint32_t>(to[i][1]) = At<uint32_t>(boards + 0xD0 + i * 4);
  }
  s.gpr[RAX] = any != 0;
}
// How many entries the list at +0x98 has: SceneBillNodeImpl (0x141A25050) asks before it takes them one by one (0x141A0C370).
PES_GUARDED(141A0BE60) { s.gpr[RAX] = (At<uint64_t>(Target(s) + 0xA0) - At<uint64_t>(Target(s) + 0x98)) / 0x18; }
// The two words the reader 0x141A0CCD0 fills last, -1 as made. INF: which is which goes by the order the node takes them in.
PES_GUARDED(141A0BE40) { GetWord(s, 0xF8); }
PES_GUARDED(141A0BE30) { GetWord(s, 0xFC); }

// Setter of the four colours of a model a cutscene shows (0x40 bytes, constructor 0x141A0ECA0): the words at +0x14 to +0x20, handed over by address, and
// at +0x24 that there are any. The readable getter 0x141A0EF90 takes the same addresses in the same order and returns that byte; the only caller,
// 0x141ECDB30, comes here only for a model with colours.
PES_GUARDED(141A0F150) {
  constexpr uint64_t kFirstColour = 0x14, kHasColours = 0x24, kFifthArgument = 0x28;
  const uint64_t colours[] = {s.gpr[RDX], s.gpr[R8], s.gpr[R9], At<uint64_t>(s.gpr[RSP] + kFifthArgument)};
  const uint64_t model = Target(s);
  for (uint64_t i = 0; i < 4; ++i) At<uint32_t>(model + kFirstColour + 4 * i) = At<uint32_t>(colours[i]);
  At<uint8_t>(model + kHasColours) = 1;
}
