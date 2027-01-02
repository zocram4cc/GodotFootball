// Five short questions (0x140508280, 0x1405082A0, 0x140509E10, 0x140509F10, 0x14050A9D0), read from PES's memory. See README.md.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"

void pes_fn_141E532D0(PesState& s);
void pes_fn_140A6CF10(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::small_tests::kNumbers;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };

constexpr uint64_t kFrameBytes = 0x28, kKind = 0x0, kFlags = 0x38, kSwitch = 0xD08;

float TicksPerSecond(PesState& s) {
  s.gpr[RSP] -= kFrameBytes;
  const float ticks = CallFromPesFrame<float>(s, pes_fn_141E532D0);
  s.gpr[RSP] += kFrameBytes;
  return ticks;
}

void TicksOfALongMoment(PesState& s) { s.gpr[RAX] = uint64_t(int64_t(TicksPerSecond(s) * kNumbers.long_s)); }

void TicksOfAShortMoment(PesState& s) { s.gpr[RAX] = uint64_t(int64_t(TicksPerSecond(s) / kNumbers.short_of_second - 1.0f)); }

// (a thing, an object) -> true: the thing is of the one kind, carries the flag, and the object answers
void FlaggedAndAnswering(PesState& s) {
  const uint64_t thing = s.gpr[RCX], object = s.gpr[RDX];
  bool answer = At<uint32_t>(thing + kKind) == kNumbers.kind_with_flag && (At<uint32_t>(thing + kFlags) >> kNumbers.flag_bit & 1);
  if (answer) {
    s.gpr[RSP] -= kFrameBytes;
    answer = CallFromPesFrame<int32_t>(s, pes_fn_140A6CF10, object, 0) != 0;
    s.gpr[RSP] += kFrameBytes;
  }
  s.gpr[RAX] = answer;
}

void IsOneOfTheCodes(PesState& s) {
  const uint32_t at = At<uint32_t>(s.gpr[RCX]) - kNumbers.first_code;
  s.gpr[RAX] = at <= 8 && (kNumbers.codes >> at & 1);
}

void NoteTheSwitch(PesState& s) {
  const uint8_t on = uint8_t(s.gpr[RDX]) != 0;
  At<uint8_t>(s.gpr[RCX] + kSwitch) = on;
  s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | on;  // PES leaves it in al
}

}  // namespace

PES_REPLACE_ANSWERS(140508280, TicksOfALongMoment, 4)
PES_REPLACE_ANSWERS(1405082A0, TicksOfAShortMoment, 4)
PES_REPLACE_ANSWERS(140509E10, FlaggedAndAnswering, 1)
PES_REPLACE_ANSWERS(140509F10, IsOneOfTheCodes, 1)
PES_REPLACE_ANSWERS(14050A9D0, NoteTheSwitch, 1, {s.gpr[RCX] + kSwitch, 1})
