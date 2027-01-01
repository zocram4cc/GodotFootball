// PES's 0x140922590: (the bearing to write, the man's number, his side's direction, where he stands, the kick's bearing) -> which way a man looks
// at a restart: at the ball; the man who takes it, at kick-off up the pitch (or at the middle), at other restarts where the kick goes; and in a
// shown scene where the scene says.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../vectors.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140439E50) X(1408BC8B0) X(1423E7FD0) X(140A44070) X(140A60F00) X(140A610B0) X(140A61740) X(140A43170) X(1405D06C0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kMainRules = 0x270, kMainPitch = 0x2AA8, kMainShow = 0x3B0 /* OPEN */;
constexpr uint64_t kRestartPlace = 0x155C, kRestart = 0x1554, kTaker = 0x173C, kSilenced = 0x1775, kBySide = 0x14C8, kPitchX10 = 0x10;
constexpr int kHalted = 7;
constexpr float kMost_deg = 80.0f;  // what 0x1408BC8B0 holds the kick-off taker's look to

void Facing(PesState& s, uint64_t out, uint64_t man_at, uint64_t direction_at, uint64_t stands) {
  const uint64_t kick = s.gpr[RSP] + 0x30;  // the sixth argument: a pointer to the kick's bearing
  s.gpr[RSP] -= 0x38;
  const uint64_t tmp = s.gpr[RSP] + 0x40, point = s.gpr[RSP] + 0x20;
  At<uint32_t>(out) = 0;
  const auto look_at = [&](uint64_t at) {
    const uint64_t bearing = CallFromPesFrame<uint64_t>(s, pes_fn_140439E50, tmp, stands, at);
    if (out != bearing) At<uint32_t>(out) = At<uint32_t>(bearing);
  };
  look_at(At<uint64_t>(At<uint64_t>(kMatchMain) + kMainRules) + kRestartPlace);

  const uint64_t rules = At<uint64_t>(At<uint64_t>(kMatchMain) + kMainRules);
  const int32_t man = At<int32_t>(man_at);
  if (At<int32_t>(rules + kTaker) == man) {
    if (At<int32_t>(rules + kRestart) == 1) {
      const uint8_t by = At<uint8_t>(rules + kSilenced);
      if (by == 0 || by == kHalted) {
        if (At<int32_t>(rules + kBySide + (man >= 11 && man < 22 ? 4 : 0)) == 1) {
          At<float>(point + 4) = 0.0f;
          At<float>(point) = float(At<int8_t>(direction_at)) * At<float>(At<uint64_t>(At<uint64_t>(kMatchMain) + kMainPitch) + kPitchX10);
          At<float>(point + 8) = At<float>(stands + 8);
          look_at(point);
          CallFromPesFrame(s, pes_fn_1408BC8B0, out, kMost_deg);
        } else {
          At<Vec3>(point) = Vec3{0.0f, 0.0f, 0.0f};
          look_at(point);
        }
      }
    } else {
      float bearing = At<float>(At<uint64_t>(kick));
      At<float>(out) = bearing;
      if (0.0f > bearing)
        At<float>(out) = bearing + 360.0f;
      else if (bearing >= 360.0f)
        At<float>(out) = bearing - 360.0f;
    }
  }

  const uint64_t show = At<uint64_t>(At<uint64_t>(kMatchMain) + kMainShow);
  if (show != 0 && CallFromPesFrame<bool>(s, pes_fn_1423E7FD0, show)) {
    const auto scene = [&] { return CallFromPesFrame<uint64_t>(s, pes_fn_140A44070, show); };
    bool one_mans = false;
    for (const int kind : {5, 4, 3, 2}) {  // asked anew for each, as PES does
      if (CallFromPesFrame<int32_t>(s, pes_fn_140A60F00, scene()) == kind) {
        one_mans = true;
        break;
      }
    }
    const bool his = one_mans && CallFromPesFrame<uint32_t>(s, pes_fn_140A610B0, scene()) == At<uint32_t>(man_at);
    if (!his && CallFromPesFrame<uint8_t>(s, pes_fn_140A61740, scene()) != 1) {
      const float where = CallFromPesFrame<float>(s, pes_fn_140A43170, show, At<uint32_t>(man_at));
      CallFromPesFrame(s, pes_fn_1405D06C0, out, where);
    }
  }
  s.gpr[RSP] += 0x38;
}

void RestartFacing(PesState& s) {
  const uint64_t out = s.gpr[RCX], man_at = s.gpr[RDX], direction_at = s.gpr[R8], stands = s.gpr[R9];
  Facing(s, out, man_at, direction_at, stands);
  s.gpr[RAX] = out;
}

}  // namespace

PES_REPLACE_ANSWERS(140922590, RestartFacing, 8, {s.gpr[1], 4})
