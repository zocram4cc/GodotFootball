// Four short ones: 0x14051C000, 0x14051E5B0, 0x140541580, 0x1405B5960. Their numbers are PES's.
// Skipped: 0x1405208E0, 0x1405B6800, 0x1405B6970, 0x1405B7200 (jumps to 0x143F..., outside the program's code).
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"

#define PES_FUNCTIONS(X) X(140A7F580) X(14051E650) X(1408C9DF0) X(14050D560)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

// (a place, a lane's number) -> the place: 25 m back, 3 m apart from -10.
void SetThePlaceOfALane(PesState& s) {
  constexpr float kBackM = -25.0f, kApartM = 3.0f, kFirstM = -10.0f;
  const uint64_t place = s.gpr[RCX];
  At<float>(place + 4) = 0.0f;
  At<float>(place) = kBackM;
  At<float>(place + 8) = float(uint8_t(s.gpr[RDX])) * kApartM + kFirstM;
  s.gpr[RAX] = place;
}

// (a side, a table of both sides, what is asked about): if 0x140A7F580 says so, 0x14051E650 answers; else the side's byte of kind 5 less
// the other's. OPEN: what the byte is.
void DifferenceBetweenTheSides(PesState& s) {
  constexpr uint64_t kFrame = 0x28, kSideBytes = 366160;
  constexpr uint32_t kKind = 5;
  const uint64_t entry = s.gpr[RSP], side_at = s.gpr[RCX], table = s.gpr[RDX], asked = s.gpr[R8];
  s.gpr[RSP] = entry - kFrame;
  if (CallFromPesFrame<bool>(s, pes_fn_140A7F580, asked)) {
    s.gpr[RSP] = entry;
    s.gpr[RCX] = side_at;
    s.gpr[RDX] = table;
    s.gpr[R8] = asked;
    pes_fn_14051E650(s);
    return;
  }
  const int side = At<int32_t>(side_at);
  const uint8_t ours = CallFromPesFrame<uint8_t>(s, pes_fn_1408C9DF0, table + uint64_t(int64_t(side) * int64_t(kSideBytes)), kKind);
  const uint32_t other = At<uint32_t>(side_at) == 0 ? 1 : 0;
  const uint8_t theirs = CallFromPesFrame<uint8_t>(s, pes_fn_1408C9DF0, table + uint64_t(other) * kSideBytes, kKind);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = uint8_t(ours - theirs);
}

// (a holder of a list of two-byte entries) -> 128 more than their count, or its own number when the list is empty.
void CountOfTheList(PesState& s) {
  constexpr uint64_t kOwn = 0x100, kBegin = 0x108, kEnd = 0x110;
  const uint64_t at = s.gpr[RCX];
  const uint64_t begin = At<uint64_t>(at + kBegin), end = At<uint64_t>(at + kEnd);
  s.gpr[RAX] = begin != end ? uint32_t(uint64_t(int64_t(end - begin) >> 1) + 128) : At<uint32_t>(at + kOwn);
}

// (where to answer a place, a man or 0): the place 0x14050D560 gives for him (kind 6), else the middle.
void PlaceOfKindSix(PesState& s) {
  constexpr uint64_t kFrame = 0x88, kAnswer = 0x30, kDefault = 0x40;
  constexpr uint32_t kKind = 6;
  struct Vec {
    float x, y, z;
  };
  const uint64_t entry = s.gpr[RSP], out = s.gpr[RCX], who = s.gpr[RDX];
  s.gpr[RSP] = entry - kFrame;
  Vec place{};
  if (who != 0) {
    const uint64_t got = CallFromPesFrame<uint64_t>(s, pes_fn_14050D560, entry - kFrame + kAnswer, kKind, who, 1u, 1u);
    if (got != entry - kFrame + kDefault) place = At<Vec>(got);
  }
  s.gpr[RSP] = entry;
  At<Vec>(out) = place;
}

}  // namespace

PES_REPLACE_ANSWERS(14051C000, SetThePlaceOfALane, 8, {s.gpr[RCX], 12})
PES_REPLACE_ANSWERS(14051E5B0, DifferenceBetweenTheSides, 1)
PES_REPLACE_ANSWERS(140541580, CountOfTheList, 4)
PES_REPLACE(1405B5960, PlaceOfKindSix, {s.gpr[RCX], 12})
