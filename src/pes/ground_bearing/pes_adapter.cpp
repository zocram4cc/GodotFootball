// Between PES's match and bearing.hpp: the bearing of a direction (0x1404A53E0).
#include <bit>
#include <cstdint>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "bearing.hpp"

#define PES_FUNCTIONS(X) X(140A92D40)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x38;  // PES's stack below its caller's: what it calls runs there

// (room for the bearing, the direction) -> the room
void Bearing(PesState& s) {
  const uint64_t entry = s.gpr[RSP], out = s.gpr[RCX];
  const Vec3& way = At<Vec3>(s.gpr[RDX]);
  s.gpr[RSP] = entry - kFrame;
  At<float>(out) = pes::ground_bearing::BearingOf(way.x, way.z, [&](float x, float z) { return CallFromPesFrame<float>(s, pes_fn_140A92D40, x, z); });
  s.gpr[RSP] = entry;
  s.gpr[RAX] = out;
}

}  // namespace

PES_REPLACE_ANSWERS(1404A53E0, Bearing, 8, {s.gpr[RCX], 4})
