// PES's 0x140929610: (where to write, from, to, frames, the keeper of the restart's limits, a man). The height of the written point is cleared.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../vectors.hpp"
#include "walk.hpp"

#define PES_FUNCTIONS(X) X(1415A1780) X(141E532D0) X(140A48A30) X(140A72E70) X(14051C030) X(140A544D0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::Vec3;
using namespace pes::restart_walk;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kMainRules = 0x270, kMainPitch = 0x2AA8, kHalfLength = 0x00, kHalfWidth = 0x04, kBoxDepth = 0x18;
constexpr uint64_t kRestart = 0x1554, kRestartSide = 0x1558, kRestartX = 0x155C, kRestartZ = 0x1564, kFirst = 0x173C, kSecond = 0x1740;
constexpr uint64_t kDirection = 0x254, kRoles = 0x4C00;
constexpr int kOneRestart = 3, kOtherRestart = 5;  // OPEN their names
constexpr uint32_t kBit = 1u << 10;               // of 0x140A72E70's answer about the restart's place
constexpr uint64_t kSideByteAt = 0xA8;

void Walk(PesState& s, uint64_t out, uint64_t from, uint64_t to, float frames, uint64_t limits, uint32_t man) {
  const Vec3 start = At<Vec3>(from);
  const uint64_t pitch = At<uint64_t>(At<uint64_t>(kMatchMain) + kMainPitch);
  const float x = Within(start.x, At<float>(pitch + kHalfLength)), z = Within(start.z, At<float>(pitch + kHalfWidth));
  const float dz = start.z - At<float>(to + 8), dx = start.x - At<float>(to);
  const float away = CallFromPesFrame<float>(s, pes_fn_1415A1780, dz * dz + dx * dx);
  const float fps = CallFromPesFrame<float>(s, pes_fn_141E532D0);
  const float whole = away / (kWalk / (fps * kPerHour));
  Vec3& point = At<Vec3>(out);
  if (whole > frames) {
    point.x = Part(x, At<float>(to), frames, whole);
    point.z = Part(z, At<float>(to + 8), frames, whole);
  } else if (out != to) {
    point = At<Vec3>(to);
  }

  uint64_t rules = At<uint64_t>(At<uint64_t>(kMatchMain) + kMainRules);
  const int32_t restart = At<int32_t>(rules + kRestart);
  const auto block = [&] {
    return CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, At<uint64_t>(kMatchMain), At<int32_t>(rules + kRestartSide));
  };
  bool keep_back = restart == kOneRestart;
  if (restart == kOtherRestart) {
    const uint64_t team = block();
    const float at_z = At<float>(rules + kRestartZ), at_x = At<float>(rules + kRestartX);
    const uint64_t side_byte = s.gpr[RSP] + kSideByteAt;
    At<uint8_t>(side_byte) = At<uint8_t>(team + kDirection);
    keep_back = (CallFromPesFrame<uint32_t>(s, pes_fn_140A72E70, At<uint64_t>(At<uint64_t>(kMatchMain) + kMainPitch), at_x, at_z, side_byte) &
                 kBit) != 0;
  }
  if (keep_back) {
    rules = At<uint64_t>(At<uint64_t>(kMatchMain) + kMainRules);
    if (At<uint32_t>(rules + kFirst) != man) {
      const uint64_t team = block();
      const int slot = man <= 21 ? int(man % 11) : 0;
      const uint32_t role = At<uint32_t>(team + kRoles + 4 * slot);
      const int side = int32_t(man) >= 11 && int32_t(man) < 22 ? 1 : 0;
      if (side == At<int32_t>(rules + kRestartSide) && role <= 1) return;  // the side's keeper and the like stay where sent
      const float direction = float(At<int8_t>(team + kDirection));
      const float depth = At<float>(At<uint64_t>(At<uint64_t>(kMatchMain) + kMainPitch) + kBoxDepth);
      if (-depth > direction * point.x) point.x = -(depth * direction);
    }
  }
  point.y = 0.0f;
  CallFromPesFrame(s, pes_fn_14051C030, limits, man, out);
  rules = At<uint64_t>(At<uint64_t>(kMatchMain) + kMainRules);
  if (At<uint32_t>(rules + kFirst) != man && At<uint32_t>(rules + kSecond) != man)
    CallFromPesFrame(s, pes_fn_140A544D0, At<uint64_t>(At<uint64_t>(kMatchMain) + kMainPitch), out, 0.0f, 0.0f);
}

void RestartWalk(PesState& s) {
  const uint64_t out = s.gpr[RCX], from = s.gpr[RDX], to = s.gpr[R8];
  const float frames = s.x_f32(3);
  const uint64_t limits = At<uint64_t>(s.gpr[RSP] + 0x28);
  const uint32_t man = At<uint32_t>(s.gpr[RSP] + 0x30);
  s.gpr[RSP] -= 0x88;
  Walk(s, out, from, to, frames, limits, man);
  s.gpr[RSP] += 0x88;
}

}  // namespace

PES_REPLACE(140929610, RestartWalk, {s.gpr[1], 12})
