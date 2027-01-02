// Eight short functions of no common matter.
#include <cmath>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"

#define PES_FUNCTIONS(X) X(140A76240) X(140A8F7C0) X(140A90D80) X(1408C5D50) X(1408C5130) X(1408C5030) X(1405FCDA0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::carrier::AddressOf;
using pes::carrier::Vec3;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

// 1405CBFA0 (., way, body, other body, out) -> whether the man's way, 40 m long, crosses the other's way to his target.
void WayCrosses(PesState& s) {
  constexpr uint64_t kBelow = 0x58, kBodyPlace = 0x55C;
  const uint64_t way = s.gpr[RDX], body = s.gpr[R8], other = s.gpr[R9], out = s.rd(s.gpr[RSP] + 0x28, 8);
  bool crosses = false;
  if (body != 0 && other != 0) {
    s.gpr[RSP] -= kBelow;
    Vec3 target = At<Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A76240, other));
    Vec3 ahead = At<Vec3>(body + kBodyPlace);
    CallFromPesFrame<uint64_t>(s, pes_fn_140A8F7C0, AddressOf(ahead), way, 40.0f);
    crosses = CallFromPesFrame<bool>(s, pes_fn_140A90D80, out, body + kBodyPlace, AddressOf(ahead), other + kBodyPlace,
                                     AddressOf(target));
    s.gpr[RSP] += kBelow;
  }
  s.gpr[RAX] = crosses;
}

// 1405CE4E0: only lays two arguments in their home slots.
void Nothing(PesState& s) {
  s.wr(s.gpr[RSP] + 0x18, s.gpr[R8], 8);
  s.wr(s.gpr[RSP] + 0x20, s.gpr[R9], 8);
}

// 1405ED220 (context, record): a depth kept in the record (+0x7B50) is pulled back when the team's line (forward counted) has gone
// more than 10 m past it.
void PullBack(PesState& s) {
  const uint64_t context = s.gpr[RCX], record = s.gpr[RDX];
  const uint32_t side = At<uint32_t>(context + 0x110);
  const uint32_t index = side <= 1 ? uint32_t(side == 0) : 0;
  const float kept = At<float>(record + 0x7B50);
  const uint64_t analysis = At<uint64_t>(context + 0x20);
  const float line = float(At<int8_t>(At<uint64_t>(context + 0x10) + 0x254)) * At<float>(analysis + 20 * uint64_t(index) + 0x38);
  if (!(line > kept) || !(std::fabs(kept - line) > 10.0f)) return;
  const float back = line - 10.0f;
  At<float>(record + 0x7B50) = 10.0f < back ? 10.0f : back;  // PES takes the smaller of the two
}

// (object, which, two numbers, of which three each): PES's 0x1408C5D50.
void SetNine(PesState& s, uint64_t object, uint32_t which, uint16_t value, uint16_t kind) {
  for (int32_t i = 0; i < 3; ++i)
    for (int32_t k = 0; k < 3; ++k) CallFromPesFrame(s, pes_fn_1408C5D50, object, which, value, kind, k, i);
}

// 1405FCDA0 (object, &which, value, kind)
void NineFor(PesState& s) {
  constexpr uint64_t kBelow = 0x48;
  const uint64_t object = s.gpr[RCX], which = s.gpr[RDX];
  const uint16_t value = uint16_t(s.gpr[R8]), kind = uint16_t(s.gpr[R9]);
  s.gpr[RSP] -= kBelow;
  for (int32_t i = 0; i < 3; ++i)
    for (int32_t k = 0; k < 3; ++k)
      CallFromPesFrame(s, pes_fn_1408C5D50, object, At<uint32_t>(which), value, kind, k, i);
  s.gpr[RSP] += kBelow;
}

// 1405FD640 (object, &man, &other man, value): for two different men, the value for each (kinds 14 and 90) by his byte at +0x147C.
void ForTwo(PesState& s) {
  constexpr uint64_t kBelow = 0x28, kNumberOf = 0x147C;
  const uint64_t object = s.gpr[RCX];
  const int32_t one = At<int32_t>(s.gpr[RDX]), other = At<int32_t>(s.gpr[R8]);
  const uint16_t value = uint16_t(s.gpr[R9]);
  if (one == 255 || other == 255 || one == other) return;
  const uint32_t others = At<uint8_t>(object + int64_t(other) + kNumberOf);
  uint32_t which = uint32_t(At<uint8_t>(object + int64_t(one) + kNumberOf)) - 1;
  s.gpr[RSP] -= kBelow;
  CallFromPesFrame(s, pes_fn_1405FCDA0, object, AddressOf(which), value, uint16_t(14));
  which = others - 1;
  CallFromPesFrame(s, pes_fn_1405FCDA0, object, AddressOf(which), value, uint16_t(90));
  s.gpr[RSP] += kBelow;
}

// 1405FD950 (object, &man): what 0x1408C5130 answers for him, set for kind 52.
void ForOne(PesState& s) {
  constexpr uint64_t kBelow = 0x38;
  const uint64_t object = s.gpr[RCX];
  const uint32_t which = uint32_t(At<uint8_t>(object + int64_t(At<int32_t>(s.gpr[RDX])) + 0x147C)) - 1;
  s.gpr[RSP] -= kBelow;
  const uint16_t value = CallFromPesFrame<uint16_t>(s, pes_fn_1408C5130, object, which, 0, 3);
  SetNine(s, object, which, value, 52);
  s.gpr[RSP] += kBelow;
}

// A list of at most a few numbers, each once: a byte per number holds its place, negative when it is not in.
void AddOnce(uint64_t list, uint64_t place_at, int32_t number) {
  if (At<int8_t>(list + place_at) >= 0) return;
  const uint32_t count = At<uint32_t>(list);
  At<int32_t>(list + 4 + 4 * uint64_t(count)) = number;
  ++At<uint32_t>(list);
  At<uint8_t>(list + place_at) = uint8_t(At<uint8_t>(list) - 1);
}

// 1405FE590 (list)
void AddThree(PesState& s) {
  const uint64_t list = s.gpr[RCX];
  AddOnce(list, 0x2D, 1);
  AddOnce(list, 0x2E, 2);
  AddOnce(list, 0x30, 4);
}

// 1405FE5E0 (list, him)
void AddForMan(PesState& s) {
  constexpr uint64_t kBelow = 0x28;
  const uint64_t list = s.gpr[RCX];
  const uint64_t him = s.gpr[RDX];  // an object, not a number: 0x1408C5030 reads its byte at +0x15
  s.gpr[RSP] -= kBelow;
  const bool yes = CallFromPesFrame<bool>(s, pes_fn_1408C5030, him, 2, 0);
  s.gpr[RSP] += kBelow;
  if (yes)
    AddOnce(list, 0x34, 8);
  else
    AddOnce(list, 0x33, 7);
  AddOnce(list, 0x31, 5);
  AddOnce(list, 0x32, 6);
}

}  // namespace

PES_REPLACE_ANSWERS(1405CBFA0, WayCrosses, 1)
PES_REPLACE(1405CE4E0, Nothing)
PES_REPLACE(1405ED220, PullBack, {s.gpr[2] + 0x7B50, 4})
PES_REPLACE(1405FCDA0, NineFor)
PES_REPLACE(1405FD640, ForTwo)
PES_REPLACE(1405FD950, ForOne)
PES_REPLACE(1405FE590, AddThree, {s.gpr[1], 0x38})
PES_REPLACE(1405FE5E0, AddForMan, {s.gpr[1], 0x38})
