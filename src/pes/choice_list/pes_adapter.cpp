// Between PES's objects and choices.hpp.
#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "choices.hpp"

#define PES_FUNCTIONS(X) X(140A48910) X(14211EE00) X(14211EF60) X(140699710) X(140699820) X(1406997A0) X(14211CB00) X(141052E30)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::carrier::Main;

constexpr uint64_t kOffered = 0x3E20, kBarred = 0xE7, kCounted = 0x32B0;  // of the object
// the list 0x14211EE00 writes: how many, a place of 4 bytes an id, a byte an id; 25 ids
constexpr uint64_t kOfferedBytes = 4 + 25 * 4 + 25;
constexpr uint64_t kKindTable = 0x1421115E4, kImageBase = 0x140000000;    // PES's jump table by kind, read where PES reads it
constexpr uint64_t kEntryBelow = 0x28;  // one register and 0x20 bytes

struct Facts {
  PesState& s;
  uint64_t object, context;

  uint64_t Part(uint64_t at) const { return At<uint64_t>(context + at); }
  uint64_t Timers() const { return Part(0x28) + 2508; }
  void Offer(int id) { CallFromPesFrame(s, pes_fn_14211EE00, object + kOffered, id); }
  bool Offered(int id) { return CallFromPesFrame<bool>(s, pes_fn_14211EF60, object + kOffered, id); }
  bool Busy() { return CallFromPesFrame<bool>(s, pes_fn_140699710, Timers()); }
  bool Flag699820() { return CallFromPesFrame<bool>(s, pes_fn_140699820, Timers()); }
  bool Flag6997A0() { return CallFromPesFrame<bool>(s, pes_fn_1406997A0, Timers()); }
  bool Held() { return At<uint8_t>(Part(0x38) + 0xD9) != 0; }
  bool StageIsThree() { return At<int32_t>(Part(0x28) + 0xB44) == 3; }
  bool AskTen() { return At<uint8_t>(CallFromPesFrame<uint64_t>(s, pes_fn_14211CB00, Part(0x38), 10)) != 0; }
  bool ShortOfTheLine() {
    const float line = At<float>(At<uint64_t>(Main() + 0x2AA8) + 0x18) - 3.0f;
    return line > At<float>(Part(0x20) + 0x40) * At<float>(Part(0) + 0x14);
  }
  bool Barred() { return At<uint8_t>(object + kBarred) != 0; }
  bool CountIsNotFour() { return CallFromPesFrame<int32_t>(s, pes_fn_141052E30, object + kCounted) != 4; }
  bool RestartIsThreeAndMarked() { return At<int32_t>(Part(0x18) + 4) == 3 && At<uint8_t>(Part(0x20) + 0x6C) != 0; }
  bool SevenAndSixWanted() { return At<uint8_t>(Part(0x38) + 0xD8) != 0 || At<int32_t>(Part(0x38) + 0xC4) == 3; }
};

// (object, context)
void OfferChoices(PesState& s) {
  using namespace pes::choice_list;
  enum Register { RCX = 1, RDX = 2, RSP = 4 };
  Facts f{s, s.gpr[RCX], s.gpr[RDX]};
  s.gpr[RSP] -= kEntryBelow;
  CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Main(), At<uint32_t>(f.Part(0)));  // asked, not used
  AlwaysOffered(f);
  const uint32_t kind = At<uint32_t>(f.Part(0x38) + 0xA0) - 1;
  // The table holds where PES jumps, as an offset in its image.
  const uint64_t target = kind <= 8 ? kImageBase + At<uint32_t>(kKindTable + 4 * uint64_t(kind)) : 0x1421114E8;
  switch (target) {
    case 0x142111389: ForTheFirstKind(f); break;
    case 0x14211144D: ForTheSecondKind(f); break;
    case 0x14211148F: ForTheThirdKind(f); break;
    case 0x1421114D3: f.Offer(9); break;
    case 0x1421114DA: f.Offer(5); break;
    case 0x1421114E1: f.Offer(13); break;
    case 0x14211154A: break;
    default: ForTheOtherKinds(f); break;
  }
  AddedAfterwards(f);
  s.gpr[RSP] += kEntryBelow;
}

}  // namespace

PES_REPLACE(1421112C0, OfferChoices, {s.gpr[1] + kOffered, kOfferedBytes})
