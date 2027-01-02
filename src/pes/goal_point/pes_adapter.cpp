// PES's 0x14058EEE0: (the point to write, unused, a man, a bearing, whether the whole way will do) -> the point.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../vectors.hpp"
#include "point.hpp"

#define PES_FUNCTIONS(X) X(140A48A10) X(140A489F0) X(14124DAD0) X(140439EF0) X(140A8F7C0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::Vec3;
using namespace pes::goal_point;

enum { RAX = 0, RCX = 1, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kMainPitch = 0x2AA8, kHalfLength = 0x00, kGoalHalfWidth = 0x08, kGoalHeight = 0x0C,
                   kBodyPlace = 0x55C, kAbility = 0x31;

void GoalPoint(PesState& s) {
  const uint64_t out = s.gpr[RCX], bearing_at = s.gpr[R9];
  const uint32_t man = uint32_t(s.gpr[R8]);
  const uint64_t slot = s.gpr[RSP] + 0x28;  // the fifth argument's, which takes the angle later
  s.gpr[RSP] -= 0x58;
  Vec3& point = At<Vec3>(out);
  point = Vec3{0.0f, 0.0f, 0.0f};
  const uint64_t pitch = At<uint64_t>(At<uint64_t>(kMatchMain) + kMainPitch);
  const float up = At<float>(pitch + kGoalHeight) * kHalfHeight;
  const uint64_t place = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, At<uint64_t>(kMatchMain), man) + kBodyPlace;
  const float bearing = At<float>(bearing_at);
  point.y = up;
  point.z = At<float>(pitch + kGoalHalfWidth) - (Crossing(bearing, At<float>(place)) ? kPostNear : kPostFar);
  if (OtherSide(At<float>(bearing_at))) point.z = point.z * -1.0f;
  const uint64_t data = CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, At<uint64_t>(kMatchMain), man);
  const uint64_t more = CallFromPesFrame<uint64_t>(s, pes_fn_14124DAD0, data);
  const float reach = float(At<uint8_t>(more + kAbility)) * kPercent / kPer;
  const float half = 0.0f > At<float>(place) ? -1.0f : 1.0f;
  const bool whole = At<uint8_t>(slot) != 0;
  point.x = (At<float>(pitch + kHalfLength) - kShortOfLine) * half;
  if (!whole) {
    const Vec3 at = At<Vec3>(place);
    const float dx = at.x - point.x, dz = at.z - point.z, within = reach * kReach;
    if (dz * dz + dx * dx > within) {  // as PES has it: the distance squared against the length
      float angle = CallFromPesFrame<float>(s, pes_fn_140439EF0, place, out);
      point.x = At<float>(place);
      point.z = At<float>(place + 8);
      if (0.0f > angle) {
        angle += 360.0f;
      } else if (angle >= 360.0f) {
        angle -= 360.0f;
      }
      At<float>(slot) = angle;
      CallFromPesFrame(s, pes_fn_140A8F7C0, out, slot, within);
    }
  }
  s.gpr[RSP] += 0x58;
  s.gpr[RAX] = out;
}

}  // namespace

PES_REPLACE_ANSWERS(14058EEE0, GoalPoint, 8, {s.gpr[1], 12}, {s.gpr[RSP] + 0x28, 4})
