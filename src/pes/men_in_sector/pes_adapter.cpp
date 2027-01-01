// PES's 0x140A4FBC0: (unused, side or 2 for both, from, bearing, width, far, near, with keepers, frames on) -> how many men.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../vectors.hpp"
#include "sector.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A48A10) X(141E532D0) X(140A6C6D0) X(140A92D40) X(140481B00)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::Vec3;
using namespace pes::men_in_sector;

enum { RAX = 0, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kMainRules = 0x270, kOnPitch = 0x1748, kRoles = 0x4BD4 /* OPEN: beside +0x4C00 */,
                   kBodyPlace = 0x55C, kVelocityAt = 0x40;

void MenInSector(PesState& s) {
  const int32_t asked = int32_t(s.gpr[RDX]);
  const uint64_t from_at = s.gpr[R8], bearing_at = s.gpr[R9];
  const uint64_t width_at = At<uint64_t>(s.gpr[RSP] + 0x28);
  const float far = At<float>(s.gpr[RSP] + 0x30), near = At<float>(s.gpr[RSP] + 0x38);
  const uint8_t with_keepers = At<uint8_t>(s.gpr[RSP] + 0x40);
  const uint64_t frames_at = s.gpr[RSP] + 0x48;
  const uint64_t rules = At<uint64_t>(At<uint64_t>(kMatchMain) + kMainRules);
  s.gpr[RSP] -= 0x108;
  uint8_t count = 0;
  for (int side = 0; side < 2; ++side) {
    if (asked != kBothSides && side != asked) continue;
    for (int k = 0; k < 11; ++k) {
      const uint32_t man = uint32_t(side * 11 + k);
      if (At<uint8_t>(rules + kOnPitch + man) == 0) continue;
      if (!with_keepers) {
        const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, At<uint64_t>(kMatchMain), side);
        if (At<int32_t>(team + kRoles + 4 * k) == 0) continue;
      }
      const auto body_of = [&] { return CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, At<uint64_t>(kMatchMain), man); };
      const Vec3 place = At<Vec3>(body_of() + kBodyPlace);
      const uint64_t body = body_of();
      const float frames = float(At<int32_t>(frames_at));
      const float fps = CallFromPesFrame<float>(s, pes_fn_141E532D0);
      const uint64_t v = CallFromPesFrame<uint64_t>(s, pes_fn_140A6C6D0, body, s.gpr[RSP] + kVelocityAt, kAhead / fps);
      const float x = frames * At<float>(v) + place.x, z = frames * At<float>(v + 8) + place.z;
      const Vec3 from = At<Vec3>(from_at);
      const float dx = x - from.x, dz = z - from.z;
      if (!InRing(dx, dz, far, near)) continue;
      float bearing = 0.0f;
      if (z != from.z || x != from.x) {
        bearing = CallFromPesFrame<float>(s, pes_fn_140A92D40, dx, dz);
        if (0.0f > bearing) bearing += 6.28318548f;
        bearing *= 57.2957764f;
      }
      const float half = At<float>(width_at) * kHalf;
      if (CallFromPesFrame<float>(s, pes_fn_140481B00, bearing_at, bearing) >= half) continue;
      ++count;
    }
  }
  s.gpr[RSP] += 0x108;
  s.gpr[RAX] = count;
}

}  // namespace

PES_REPLACE_ANSWERS(140A4FBC0, MenInSector, 1)
