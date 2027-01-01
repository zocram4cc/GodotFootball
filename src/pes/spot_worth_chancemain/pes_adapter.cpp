// Between PES's match and rules.hpp: 0x14061A400, asked by 0x1406192D0.
#include <cmath>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X) X(140A62780) X(140A92D40) X(140A4DB20)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::AddressOf;
using pes::shape::Vec3;
using namespace pes::spot_worth;

enum { RCX = 1, RSP = 4, R8 = 8 };

constexpr uint64_t kObjectFirst = 0x0, kObjectTeam = 0x8, kObjectWhich = 0x18, kTeamForward = 0x254;
constexpr float kDegrees = 57.2957763671875f, kFullTurn_rad = 6.2831854820251465f;

float Worth(PesState& s, uint64_t object, const Vec3& spot) {
  const auto Place = [&](Vec3& out) {
    const uint32_t which = At<uint32_t>(object + kObjectWhich);
    CallFromPesFrame(s, pes_fn_140A62780, AddressOf(out), At<uint64_t>(object + kObjectFirst), uint8_t(which == 0));
  };
  Vec3 first{}, second{};
  Place(first);
  Place(second);  // PES asks twice, the same
  const float dx = second.x - spot.x, dz = second.z - spot.z;
  const float near = Nearness(std::sqrt(dz * dz + dx * dx));
  float heading = 0.0f;
  if (!(spot.z == first.z && spot.x == first.x)) {
    heading = CallFromPesFrame<float>(s, pes_fn_140A92D40, spot.x - first.x, spot.z - first.z);
    if (0.0f > heading) heading += kFullTurn_rad;
    heading *= kDegrees;
  }
  float wanted[4] = {};
  CallFromPesFrame(s, pes_fn_140A4DB20, AddressOf(wanted),
                   uint32_t(At<uint8_t>(At<uint64_t>(object + kObjectTeam) + kTeamForward)));
  return Direction(heading, wanted[0]) + near;
}

// (object, unused, spot) -> worth, 0 to 200
void Ask(PesState& s) {
  constexpr uint64_t kBelow = 0x98;  // one register and 0x90 bytes
  const uint64_t object = s.gpr[RCX];
  const Vec3& spot = At<const Vec3>(s.gpr[R8]);
  s.gpr[RSP] -= kBelow;
  const float worth = Worth(s, object, spot);
  s.gpr[RSP] += kBelow;
  s.set_x_f32(0, worth);
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(14061A400, Ask)
