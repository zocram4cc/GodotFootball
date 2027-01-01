// Between PES's match and the list of both sides by their distance to a point (0x140A794C0, asked by 0x140699960): every man, one who is not on
// the pitch at 10000 m, each side sorted by 0x140A79640, which also says each man's place in it.
#include <cmath>
#include <cstdint>
#include <cstring>

#include "../defence_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"

#define PES_FUNCTIONS(X) X(1404567E0) X(140A48A10) X(140A79640)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using namespace pes::carrier;
using namespace pes::defence;
using pes::At;
using pes::CallFromPesFrame;

enum Register { RAX = 0, RCX = 1, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kCounts = 0xB0, kRanks = 0xB2, kBytes = 0xC8;
constexpr float kNotThere = 10000.0f;

void List(PesState& s, uint64_t out, uint64_t point, uint8_t order) {
  CallFromPesFrame(s, pes_fn_1404567E0, out);
  const uint64_t match = At<uint64_t>(At<uint64_t>(kMatchMain) + kMainMatch);
  for (uint32_t side = 0; side < 2; ++side) {
    At<uint8_t>(out + kCounts + side) = 0;
    for (uint32_t k = 0; k < 11; ++k) At<uint64_t>(out + (side * 11 + k) * 8) = 255;
  }
  std::memset(reinterpret_cast<void*>(out + kRanks), 10, 22);

  for (uint32_t man = 0; man < 22; ++man) {
    float distance = kNotThere;
    if (At<uint8_t>(match + kMatchOnThePitch + man) != 0) {
      const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, At<uint64_t>(kMatchMain), man);
      const float dz = At<float>(body + kMotionPosition + 8) - At<float>(point + 8);
      const float dx = At<float>(body + kMotionPosition) - At<float>(point);
      distance = std::sqrt(dz * dz + dx * dx);
    }
    const uint32_t side = man >= 11;
    const uint64_t entry = out + uint64_t(At<uint8_t>(out + kCounts + side) + side * 11) * 8;
    At<uint32_t>(entry) = man;
    At<float>(out + uint64_t(At<uint8_t>(out + kCounts + side) + side * 11) * 8 + 4) = distance;
    At<uint8_t>(out + kCounts + side) = uint8_t(At<uint8_t>(out + kCounts + side) + 1);
  }
  CallFromPesFrame(s, pes_fn_140A79640, out, uint32_t(order));
}
// (out, unused, point, order) -> out
void AskList(PesState& s) {
  constexpr uint64_t kBelow = 0x48;  // three registers and 48 bytes
  const uint64_t out = s.gpr[RCX], point = s.gpr[R8];
  const uint8_t order = uint8_t(s.gpr[R9]);
  s.gpr[RSP] -= kBelow;
  List(s, out, point, order);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = out;
}

}  // namespace

PES_REPLACE_ANSWERS(140A794C0, AskList, 8, {s.gpr[RCX], kBytes})
