// Between PES's match and spot.hpp.
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "spot.hpp"

#define PES_FUNCTIONS(X) X(140A489F0) X(14124DAD0) X(140A92C80)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using namespace pes::carrier;
using namespace pes::restart_spot;
using pes::At;
using pes::CallFromPesFrame;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

// The spot in the corner: 0.9 m out, inwards by the taker's foot. With no taker, a fixed place.
Vec3 Corner(PesState& s, uint64_t field, uint64_t from, uint32_t taker) {
  float x, z;
  if (taker > 21) {
    x = At<float>(field) - kCornerOfNobodyIn;
    z = At<float>(field + 4) - kCornerOfNobodyAside;
  } else {
    const uint64_t player = CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, At<uint64_t>(kMatchMain), taker);
    const uint64_t gifts = CallFromPesFrame<uint64_t>(s, pes_fn_14124DAD0, player);
    const float corner = Side(At<float>(from + 8)) * Side(At<float>(from));
    const float footed = float(At<uint8_t>(gifts + 0x34) != 0 ? 1 : -1);
    const float angle = footed * corner <= 0.0f ? kCornerInDegrees : kCornerOutDegrees;
    x = CallFromPesFrame<float>(s, pes_fn_140A92C80, angle, kCornerArc) + At<float>(field);
    z = CallFromPesFrame<float>(s, pes_fn_140A92C80, angle + kQuarter, kCornerArc) + At<float>(field + 4);
  }
  return {x * Side(At<float>(from)), 0.0f, z * (0.0f > At<float>(from + 8) ? -1.0f : 1.0f)};
}

// (out, restart, field, where it left play, taker) -> out
void AskSpot(PesState& s) {
  constexpr uint64_t kBelow = 0x88;  // one register and 128 bytes
  const uint64_t out = s.gpr[RCX], field = s.gpr[R8], from = s.gpr[R9];
  const uint32_t restart = uint32_t(s.gpr[RDX]);
  const uint32_t taker = uint32_t(s.rd(s.gpr[RSP] + 0x28, 4));
  Vec3 spot{};
  switch (restart) {
    case kThrowIn:
      spot = {At<float>(from), 0.0f, (At<float>(field + 4) + kOffTheTouchline) * Side(At<float>(from + 8))};
      break;
    case kGoalKick:
      spot = {(At<float>(field + 0x10) + kBeyondTheGoalArea) * Side(At<float>(from)), 0.0f,
              (0.0f > At<float>(from + 8) ? -1.0f : 1.0f) * kGoalKickAside};
      break;
    case kCorner:
      s.gpr[RSP] -= kBelow;
      spot = Corner(s, field, from, taker);
      s.gpr[RSP] += kBelow;
      break;
    case kPenalty:
      spot.x = At<float>(field + 0x20) * Side(At<float>(from));
      break;
    case kKickOff:
    case kOther:
      break;
    default:
      spot = At<const Vec3>(from);
      break;
  }
  At<Vec3>(out) = spot;
  s.gpr[RAX] = out;
}

}  // namespace

PES_REPLACE_ANSWERS(14050D280, AskSpot, 8, {s.gpr[RCX], sizeof(Vec3)})
