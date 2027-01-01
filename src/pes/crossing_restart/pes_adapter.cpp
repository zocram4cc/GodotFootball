// PES's 0x140A532F0: (unused, the restart's place, the side, the kind of restart) -> yes or no.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../vectors.hpp"
#include "restart.hpp"

#define PES_FUNCTIONS(X) X(140A48A30)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::Vec3;
using namespace pes::crossing_restart;

enum { RAX = 0, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kMainRules = 0x270, kMainPitch = 0x2AA8, kIndirect = 0x11D4 /* OPEN */, kDirection = 0x254,
                   kBoxDepth = 0x18, kBoxHalfWidth = 0x1C;

void CrossingRestart(PesState& s) {
  const int32_t kind = int32_t(s.gpr[R9]);
  const uint64_t point = s.gpr[RDX];
  const int side = int32_t(s.gpr[R8]);
  if (kind == kAlways) {
    s.gpr[RAX] = 1;
    return;
  }
  s.gpr[RAX] = 0;
  if (kind != kWhenWideAndDeep || At<int32_t>(At<uint64_t>(At<uint64_t>(kMatchMain) + kMainRules) + kIndirect) != 0) return;
  const Vec3 at = At<Vec3>(point);
  s.gpr[RSP] -= 0x38;
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, At<uint64_t>(kMatchMain), side);
  s.gpr[RSP] += 0x38;
  const float direction = float(At<int8_t>(team + kDirection));
  const uint64_t pitch = At<uint64_t>(At<uint64_t>(kMatchMain) + kMainPitch);
  s.gpr[RAX] = WideAndDeep(at.x * direction, at.z * direction, At<float>(pitch + kBoxHalfWidth), At<float>(pitch + kBoxDepth));
}

}  // namespace

PES_REPLACE_ANSWERS(140A532F0, CrossingRestart, 1)
