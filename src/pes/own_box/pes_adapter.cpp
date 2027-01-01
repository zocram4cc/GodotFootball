// Between PES's match and own_box.hpp (0x140A4C820).
#include <cmath>
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "own_box.hpp"

#define PES_FUNCTIONS(X) X(140A48A10) X(140A48A30)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::Call;

enum { RAX = 0, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x38, kTeamForward = 0x254, kFieldBoxHalfWidth = 0x1C;

bool Answer(PesState& s, uint32_t man, uint32_t side) {
  if (man >= kPlayers) return false;
  const uint64_t motion = Call<uint64_t>(s, pes_fn_140A48A10, Main(), man);
  if (motion == 0) return false;
  const Vec3 at = At<Vec3>(motion + kMotionPosition);
  const pes::own_box::Area area{FieldAt(kFieldHalfLength), FieldAt(kFieldBoxLine), FieldAt(kFieldBoxHalfWidth)};
  // PES asks for the side's way only of a man within the area's lines.
  if (std::fabs(at.z) > area.box_half_width || area.box_line > std::fabs(at.x) || std::fabs(at.x) > area.half_length) return false;
  const int way = At<uint8_t>(Call<uint64_t>(s, pes_fn_140A48A30, Main(), side) + kTeamForward);
  return pes::own_box::IsInOwnPenaltyArea(at.x, at.z, area, way);
}

// (the teams, the man, the side)
void IsInOwnBox(PesState& s) {
  const uint32_t man = uint32_t(s.gpr[RDX]), side = uint32_t(s.gpr[R8]);
  const uint64_t entry = s.gpr[RSP];
  s.gpr[RSP] = entry - kFrame;
  const bool in = Answer(s, man, side);
  s.gpr[RSP] = entry, s.gpr[RAX] = in;
}

}  // namespace

PES_REPLACE_ANSWERS(140A4C820, IsInOwnBox, 1)
