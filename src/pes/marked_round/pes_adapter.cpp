// Between PES's match and the question whether every opponent round a point is marked (0x1405A7270, asked by 0x14059BA60): for each man of the
// other side within 4 m of it, the man of the asker's side with the same number has the order to mark, and the opponent has somebody else of
// that side (0x140A62850) within 6.5 m (0x140A4C9A0).
#include <cstdint>

#include "../defence_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_names.hpp"
#include "../pes_replace.hpp"

#define PES_FUNCTIONS(X) X(140A48A10) X(140A48A30) X(140A62850) X(140A4C9A0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using namespace pes::carrier;
using namespace pes::defence;
using pes::At;
using pes::CallFromPesFrame;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

constexpr float kRoundThePointM2 = 16.0f;  // square metres: 4 m
constexpr float kMarkerWithinM = 6.5f;

bool AllMarkedRound(PesState& s, uint64_t self, uint32_t man, uint64_t point) {
  const uint32_t side = int32_t(man) >= 11 && int32_t(man) < 22;
  const uint64_t match = At<uint64_t>(At<uint64_t>(kMatchMain) + kMainMatch);
  for (uint32_t k = 0; k < 11; ++k) {
    const uint32_t opponent = (side < 2 ? side ^ 1 : 0) * 11 + k;
    if (opponent > 21 || At<uint8_t>(match + kMatchOnThePitch + opponent) == 0) continue;
    const uint64_t place = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, At<uint64_t>(kMatchMain), opponent) + kMotionPosition;
    const float dz = At<float>(place + 8) - At<float>(point + 8), dx = At<float>(place) - At<float>(point);
    if (dz * dz + dx * dx > kRoundThePointM2) continue;
    const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, At<uint64_t>(kMatchMain), side);
    if (At<int32_t>(team + kTeamOrders + k * 4) != kMark) return false;
    const uint32_t marker = CallFromPesFrame<uint32_t>(s, pes_fn_140A62850, self, opponent);
    if (marker > 21 || marker == man) return false;
    if (!CallFromPesFrame<bool>(s, pes_fn_140A4C9A0, self, marker, kMarkerWithinM)) return false;
  }
  return true;
}
// (self, man, point)
void AskAllMarkedRound(PesState& s) {
  constexpr uint64_t kBelow = 0x68;  // five registers and 0x40 bytes
  const uint64_t self = s.gpr[RCX], point = s.gpr[R8];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] -= kBelow;
  const bool marked = AllMarkedRound(s, self, man, point);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = marked;
}

}  // namespace

PES_REPLACE_ANSWERS(1405A7270, AskAllMarkedRound, 1)
