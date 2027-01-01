// May this man's present state be broken off (0x140A63DA0)? See README.md.
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X) X(140A48910) X(140A53F90) X(140A6E220) X(141E532D0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::AddressOf;
using pes::shape::Main;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x38;

// (context, man, flag out, asked)
void StateMayBreak(PesState& s) {
  using pes::state_break::kNumbers;
  constexpr uint64_t kKind = 0x1, kBits = 0x8, kDone = 0x1A, kAll = 0x1C, kUnknown22 = 0x22, kStep = 0x3C, kUnknown44 = 0x44;
  constexpr uint64_t kMainBall = 0x40;
  const uint64_t rsp = s.gpr[RSP], context = s.gpr[RCX], flag = s.gpr[R8];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  const bool asked = uint8_t(s.gpr[R9]) != 0;
  s.gpr[RSP] = rsp - kFrame;
  const uint64_t state = CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Main(), man);
  const int kind = At<int8_t>(state + kKind);
  const auto bit = [&](int n) { return (At<uint32_t>(state + kBits) >> n) & 1; };
  bool may = false, mark = false;
  if (kind >= 8 && kind <= 10) {
    if (At<uint8_t>(state + kStep) == 7) {
      if (bit(15) || !asked) may = true;
      else mark = true;
    }
  } else if (kind >= 11 && kind <= 14) {
    may = bit(15) || !asked;
    if (kind == 13 && At<uint8_t>(state + kUnknown44) == 4) may = false, mark = true;
    else mark = !may;
  } else if (kind == 56 || kind == 58 || kind == 60 || kind == 61) {
    uint32_t tmp = 255;
    if (!(kNumbers.ball_high_m > At<float>(At<uint64_t>(Main() + kMainBall) + 4)) ||
        CallFromPesFrame<bool>(s, pes_fn_140A53F90, context, AddressOf(tmp))) {
      mark = true;
    } else if (CallFromPesFrame<bool>(s, pes_fn_140A6E220, state)) {
      if (At<uint16_t>(state + kAll) > 0) may = true;
      else {
        const uint16_t other = At<uint16_t>(state + kUnknown22);
        may = other > At<uint16_t>(state + kDone) || other == 0;
        mark = !may;
      }
    } else if (At<uint16_t>(state + kAll) > 0) {
      may = true;
    } else {
      const float rate = CallFromPesFrame<float>(s, pes_fn_141E532D0);
      may = At<uint16_t>(state + kDone) < uint16_t(int64_t(rate * kNumbers.long_enough_s + 0.5f));
      mark = !may;
    }
  } else if (bit(16)) {
    may = At<uint8_t>(state + kUnknown44) != 4;
    mark = !may;
  }
  if (mark) At<uint8_t>(flag) = 1;
  s.gpr[RSP] = rsp;
  s.gpr[RAX] = may;
}

}  // namespace

PES_REPLACE_ANSWERS(140A63DA0, StateMayBreak, 1, {s.gpr[R8], 1})
