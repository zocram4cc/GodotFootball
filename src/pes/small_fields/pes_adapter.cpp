// Between PES's match and fields.hpp.
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "fields.hpp"

#define PES_FUNCTIONS(X) \
  X(140A3E190) X(140A533A0) X(140510B50) X(140A62EA0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::small_fields;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RSP = 4 };
constexpr uint64_t kFrame = 0x28;  // PES's stack below its caller's
constexpr uint64_t kVtable = 0x1425C5880;

void ByteC4Replaced(PesState& s) { s.gpr[RAX] = At<uint8_t>(s.gpr[RCX] + 0xC4); }
void WordBCReplaced(PesState& s) { s.gpr[RAX] = At<uint32_t>(s.gpr[RCX] + 0xBC); }
void ClearC4Replaced(PesState& s) { At<uint8_t>(s.gpr[RCX] + 0xC4) = 0; }
void ClearA8Replaced(PesState& s) { At<uint8_t>(s.gpr[RCX] + 0xA8) = 0; }

void ClearTheMenReplaced(PesState& s) {
  const uint64_t self = s.gpr[RCX];
  At<uint32_t>(self + 0xAC) = kNumbers.no_man;
  At<uint32_t>(self + 0xC0) = 0;
  At<uint32_t>(self + 0xB0) = kNumbers.no_man;
  At<uint32_t>(self + 0xB4) = kNumbers.fresh_b4;
  At<uint64_t>(self + 0xB8) = kNumbers.fresh_b8;
}

// 0x140510C10: 0x140A533A0, or else the crossing free kick.
void EitherReplaced(PesState& s) {
  const uint64_t entry = s.gpr[RSP], self = s.gpr[RCX];
  s.gpr[RSP] = entry - kFrame;
  const bool yes = CallFromPesFrame<bool>(s, pes_fn_140A533A0, self, 0) || CallFromPesFrame<bool>(s, pes_fn_140510B50, self);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = yes;
}

class Events {
 public:
  Events(PesState& s, uint64_t self) : s_(s), self_(self), list_(At<uint64_t>(self + kTeamsBallEvents)) {}
  int Look(int k) {
    first_ = Event(k);
    return At<int32_t>(first_);
  }
  int LookAtTheNext(int k) {
    next_ = Event(k);
    return At<int32_t>(next_);
  }
  bool SameWord() const { return At<uint32_t>(first_ + 4) == At<uint32_t>(next_ + 4); }
  uint32_t ManOfTheNext() { return CallFromPesFrame<uint32_t>(s_, pes_fn_140A62EA0, self_, At<uint64_t>(next_ + 4)); }

 private:
  uint64_t Event(int k) { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A3E190, list_, k); }
  PesState& s_;
  const uint64_t self_, list_;
  uint64_t first_ = 0, next_ = 0;
};

void ManAfterKindFiveReplaced(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Events events(s, s.gpr[RCX]);
  s.gpr[RSP] = entry - kFrame;
  const uint32_t man = ManAfterKindFive(events);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = man;
}

void ConstructReplaced(PesState& s) {
  const uint64_t self = s.gpr[RCX];
  At<uint64_t>(self) = kVtable;
  At<uint32_t>(self + 0x08) = 0;
  At<uint8_t>(self + 0x0C) = 0;
  At<uint64_t>(self + 0x10) = 0;
  At<uint64_t>(self + 0x18) = 0;
  At<uint8_t>(self + 0x20) = 0;
  At<uint32_t>(self + 0x24) = 0;
  At<uint8_t>(self + 0x28) = 0;
  s.gpr[RAX] = self;
}

}  // namespace

PES_REPLACE_ANSWERS(14050F560, ByteC4Replaced, 1)
PES_REPLACE_ANSWERS(14050F570, WordBCReplaced, 4)
PES_REPLACE(140510950, ClearC4Replaced, {s.gpr[RCX] + 0xC4, 1})
PES_REPLACE(140510960, ClearTheMenReplaced, {s.gpr[RCX] + 0xAC, 0x18})
PES_REPLACE(1405109A0, ClearA8Replaced, {s.gpr[RCX] + 0xA8, 1})
PES_REPLACE_ANSWERS(140510C10, EitherReplaced, 1)
PES_REPLACE_ANSWERS(140511020, ManAfterKindFiveReplaced, 4)
PES_REPLACE_ANSWERS(140512CA0, ConstructReplaced, 8, {s.gpr[RCX], 0x29})
