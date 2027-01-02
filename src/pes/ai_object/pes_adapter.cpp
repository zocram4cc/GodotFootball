// The engine's side of these five: PES's records, laid out as PES has them.
#include <cstdint>
#include <cstring>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "add.hpp"

#define PES_FUNCTIONS(X)                                                                                                             \
  X(141B55830) X(140A85820) X(1404339F0) X(141B55730) X(140921170) X(140921B20) X(140922FF0) X(140923200) X(140924300)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x80;  // of Reset
// PES's own room below their callers, so that what they ask runs where it does in PES.
constexpr uint64_t kLetGoFrame = 0x28, kBlockFrame = 0x28, kOpenFrame = 0x68;

template <class R, class... A>
R Method(PesState& s, uint64_t object, uint64_t slot, A... args) {
  return CallFromPesFrame<R>(s, pes_dispatch_lookup(At<uint64_t>(At<uint64_t>(object) + slot)).fn, object, args...);
}

// (the record): let its resource go, once.
void LetGo(PesState& s) {
  constexpr uint64_t kResource = 0x10, kBlock = 0x20, kReleased = 0x18, kOwner = 0x10, kRelease = 0x1404335C0;
  const uint64_t record = s.gpr[RCX], entry = s.gpr[RSP];
  if (At<uint64_t>(record + kBlock) == 0) return;
  s.gpr[RSP] = entry - kLetGoFrame;
  const uint64_t resource = At<uint64_t>(record + kResource);
  if (__atomic_exchange_n(&At<int32_t>(resource + kReleased), 1, __ATOMIC_SEQ_CST) == 0) {
    const uint64_t owner = At<uint64_t>(resource + kOwner);
    const uint64_t manager = CallFromPesFrame<uint64_t>(s, pes_fn_141B55830);
    Method<void>(s, manager, 0x88, owner, kRelease, resource + kReleased);
  }
  At<uint64_t>(record + kBlock) = 0;
  s.gpr[RSP] = entry;
}

// (the record): as new.
void Reset(PesState& s) {
  const uint64_t record = s.gpr[RCX], entry = s.gpr[RSP];
  s.gpr[RSP] = entry - kFrame;
  CallFromPesFrame<void>(s, pes_fn_140A85820, record + 0x874);
  CallFromPesFrame<void>(s, pes_fn_140A85820, record);
  CallFromPesFrame<void>(s, pes_fn_140A85820, record + 0x10E8);
  s.gpr[RSP] = entry;
  constexpr uint32_t kMinusOne = 0xBF800000;  // -1.0f
  At<uint32_t>(record + 0x195C) = 0;
  At<uint32_t>(record + 0x1974) = 0;
  At<uint8_t>(record + 0x1960) = 0;
  At<uint32_t>(record + 0x1964) = 0;
  At<uint16_t>(record + 0x197D) = 0;
  for (uint64_t at : {0x19C0, 0x19C8, 0x19D0, 0x19D8}) At<uint64_t>(record + at) = 0;
  At<uint8_t>(record + 0x197C) = 0;
  At<uint8_t>(record + 0x19AD) = 0;
  At<uint32_t>(record + 0x19B0) = kMinusOne;
  At<uint8_t>(record + 0x197F) = 0;
  At<uint32_t>(record + 0x1980) = kMinusOne;
  At<uint32_t>(record + 0x19B4) = kMinusOne;
  At<uint16_t>(record + 0x19B8) = 0;
}

// (the record) -> its data block, opened on the first ask.
void Block(PesState& s) {
  constexpr uint64_t kOpened = 0x08, kResource = 0x10, kBlock = 0x20, kLoaded = 0x10, kInLoaded = 5576;
  const uint64_t record = s.gpr[RCX], entry = s.gpr[RSP];
  s.gpr[RSP] = entry - kBlockFrame;
  if (At<uint8_t>(record + kOpened) == 0) {
    const uint64_t first = Method<uint64_t>(s, record, 0x10);
    const uint64_t second = Method<uint64_t>(s, record, 0x08);
    CallFromPesFrame<void>(s, pes_fn_1404339F0, record, second, first);
    At<uint8_t>(record + kOpened) = 1;
  }
  s.gpr[RSP] = entry;
  if (At<uint64_t>(record + kBlock) == 0) At<uint64_t>(record + kBlock) = At<uint64_t>(At<uint64_t>(record + kResource) + kLoaded) + kInLoaded;
  s.gpr[RAX] = At<uint64_t>(record + kBlock);
}

// (the record, a name, another): ask for the resource once.
void Open(PesState& s) {
  constexpr uint64_t kOpened = 0x08, kResource = 0x10, kNoName = 0x142543E35;
  constexpr uint64_t kMake = 0x140421F40, kSecondCall = 0x14091D550, kThirdCall = 0x14048B6A0, kFourthCall = 0x141863350;
  constexpr uint64_t kSecondAt = 0x40, kFirstAt = 0x50;
  struct Name {
    uint64_t text, length;
  };
  const uint64_t record = s.gpr[RCX], first = s.gpr[RDX], second = s.gpr[R8], entry = s.gpr[RSP];
  if (At<uint8_t>(record + kOpened) != 0) return;
  const auto name = [](uint64_t text) {
    return Name{text != 0 ? text : kNoName, text != 0 ? std::strlen(&At<char>(text)) : 0};
  };
  s.gpr[RSP] = entry - kOpenFrame;
  At<Name>(s.gpr[RSP] + kSecondAt) = name(second);
  At<Name>(s.gpr[RSP] + kFirstAt) = name(first);
  CallFromPesFrame<void>(s, pes_fn_141B55730, s.gpr[RSP] + kFirstAt, s.gpr[RSP] + kSecondAt, record + kResource, kMake, uint32_t{1},
                         kSecondCall, kThirdCall, kFourthCall);
  At<uint8_t>(record + kOpened) = 1;
  s.gpr[RSP] = entry;
}

// (the record)
void Add(PesState& s) {
  const uint64_t record = s.gpr[RCX];
  pes::ai_object::AddCapped(At<uint8_t[6]>(record + 0x1A45C), At<uint8_t[6]>(record + 0x1A468), At<uint8_t[6]>(record + 0x1A474));
}

}  // namespace

PES_REPLACE_ORDERS(140921170, LetGo, {s.gpr[RCX], 0x28},
                   {(pes::At<uint64_t>(s.gpr[RCX] + 0x10) ? pes::At<uint64_t>(s.gpr[RCX] + 0x10) : s.gpr[RCX]) + 0x18, 4})
PES_REPLACE_ANSWERS(140921B20, Reset, 0, {s.gpr[RCX], 0x19E0})
PES_REPLACE_ORDERS_ANSWERS(140922FF0, Block, 8, {s.gpr[RCX], 0x28})
PES_REPLACE_ORDERS(140923200, Open, {s.gpr[RCX], 0x28})
PES_REPLACE_ANSWERS(140924300, Add, 0, {s.gpr[RCX] + 0x1A474, 6})
