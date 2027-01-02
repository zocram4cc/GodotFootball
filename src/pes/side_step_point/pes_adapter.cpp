// Between PES's match and rules.hpp (0x1405BA100): (state kept, command, record, input, the match's AI). It picks the side (state +0x20, -1 or
// +1) and the point to that side of the record's place. What the three records are for is OPEN.
#include <cmath>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X)                                                                                                        \
  X(140A6C6D0) X(140A8F7C0) X(140A90FD0) X(140A3E190) X(140470D60) X(1404583B0) X(1405AEF10) X(1405B8DC0) X(140A76270)       \
  X(141E532D0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::touch::AddressOf;
using pes::touch::Vec3;
using namespace pes::side_step_point;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
// PES's stack below its caller's, and where the things lent to its functions lie on it.
constexpr uint64_t kFrame = 0x148, kVelocityAt = 0x60, kAheadAt = 0x70, kBehindAt = 0x80, kNearestAt = 0x90, kHeadingAt = 0xA0, kSumAt = 0xA4,
                   kPointAt = 0xB0;
constexpr float kSlowest_m_s = 0.6944444f;
// The state kept (rcx), the command (rdx), the record (r8) and the input (r9).
constexpr uint64_t kStateZero = 0x08, kStatePoint = 0x0C, kStateSide = 0x20, kStateSince = 0x24, kStateOf = 0x28, kStateTarget = 0x30;
constexpr uint64_t kCommandPoint = 0x20, kCommandRest = 0x68;
constexpr uint64_t kRecordKind = 0x00, kRecordSideKept = 0x04, kRecordLinePoint = 0x1C, kRecordHeading = 0x44, kRecordFacing = 0x5C,
                   kRecordPlace = 0x70;
constexpr uint64_t kInputOf = 0x00, kInputPlayer = 0x04, kInputPoint = 0x08, kInputHeading = 0x14, kInputSpeed = 0x24, kInputStep = 0x38;

void Step(PesState& s, uint64_t state, uint64_t command, uint64_t record, uint64_t input, uint64_t teams) {
  const Numbers& n = kPes;
  const auto ticks_per_s = [&] { return CallFromPesFrame<float>(s, pes_fn_141E532D0); };
  const auto slot = [&](uint64_t at) { return s.gpr[RSP] + at; };
  At<int32_t>(state + kStateZero) = 0;
  const float turn = TurnBetween(At<float>(record + kRecordHeading), At<float>(input + kInputHeading));
  float& side = At<float>(state + kStateSide);
  side = SideOf(turn);
  const uint32_t player = At<uint32_t>(input + kInputPlayer);
  if (player < 22) {
    const uint64_t motion = AddressOf(pes::touch::MotionOf(s, player));
    const Vec3& velocity =
        At<Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A6C6D0, motion, slot(kVelocityAt), kSlowest_m_s / ticks_per_s()));
    At<Vec3>(slot(kAheadAt)) = At<Vec3>(record + kRecordLinePoint);
    At<Vec3>(slot(kBehindAt)) = At<Vec3>(record + kRecordLinePoint);
    CallFromPesFrame<void>(s, pes_fn_140A8F7C0, slot(kAheadAt), input + kInputHeading, n.line_half_length);
    CallFromPesFrame<void>(s, pes_fn_140A8F7C0, slot(kBehindAt), input + kInputHeading, -n.line_half_length);
    const Vec3& place = At<Vec3>(record + kRecordPlace);
    CallFromPesFrame<void>(s, pes_fn_140A90FD0, slot(kNearestAt), slot(kAheadAt), slot(kBehindAt), record + kRecordPlace);
    const Vec3& nearest = At<Vec3>(slot(kNearestAt));
    if (!(nearest.y < 0.0f)) {
      const float px = place.x - nearest.x, pz = place.z - nearest.z;
      const float from_the_line = pz * pz + px * px;
      const Vec3& point = At<Vec3>(input + kInputPoint);
      const float qx = point.x - nearest.x, qz = point.z - nearest.z;
      const float weight = WeightAlongTheLine(std::sqrt(qz * qz + qx * qx));
      const float pace = n.pace_m / (ticks_per_s() * n.pace_s);
      const float speed = std::sqrt(velocity.y * velocity.y + velocity.x * velocity.x + velocity.z * velocity.z);
      const uint8_t doing = At<uint8_t>(AddressOf(pes::touch::DoingOf(s, player)) + 0x40);
      bool by_heading = true;
      if (IsNearTheLine(weight, !(speed < pace), from_the_line)) {
        bool kept = false;
        if (At<int32_t>(record + kRecordKind) == 0) {
          const uint64_t event = CallFromPesFrame<uint64_t>(s, pes_fn_140A3E190, At<uint64_t>(teams + pes::touch::kTeamsEvents), 0);
          kept = At<uint32_t>(event + 0x10) < At<uint32_t>(state + kStateSince) || doing == n.doing_that_keeps ||
                 n.on_the_line_squared > from_the_line;
        }
        if (kept) {
          At<uint32_t>(state + kStateSide) = At<uint32_t>(record + kRecordSideKept);
          by_heading = false;
        } else {
          const uint64_t aside =
              CallFromPesFrame<uint64_t>(s, pes_fn_140470D60, input + kInputHeading, slot(kSumAt), side * n.side);
          const float off = CallFromPesFrame<float>(s, pes_fn_1404583B0, motion + 0x554, aside);
          const float now = std::sqrt(velocity.y * velocity.y + velocity.x * velocity.x + velocity.z * velocity.z);
          const float slow = n.pace_m / (ticks_per_s() * n.slow_pace_s);
          if (now >= slow || off > n.facing_away) {
            side = SideOf(CallFromPesFrame<float>(s, pes_fn_1405AEF10, input + kInputHeading, record + kRecordFacing));
            by_heading = false;
          }
        }
      }
      if (by_heading) side = SideOf(turn);
    }
  }

  const float heading =
      At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140470D60, input + kInputHeading, slot(kSumAt), side * n.side));
  Vec3& to = At<Vec3>(slot(kPointAt));
  to = At<Vec3>(record + kRecordPlace);
  At<float>(slot(kHeadingAt)) = heading;
  CallFromPesFrame<void>(s, pes_fn_140A8F7C0, slot(kPointAt), slot(kHeadingAt), At<float>(input + kInputStep));
  CallFromPesFrame<void>(s, pes_fn_1405B8DC0, slot(kPointAt), record, input, teams);
  if (n.no_speed > std::fabs(At<float>(input + kInputSpeed))) {  // a speed that is no number does not snap, as PES
    const Vec3& at = pes::touch::MotionOf(s, player).at;
    const float x = at.x - to.x, z = at.z - to.z;
    if (n.already_there_squared > z * z + x * x) to = at;
  }
  At<Vec3>(state + kStatePoint) = to;
  At<Vec3>(command + kCommandPoint) = At<Vec3>(state + kStatePoint);
  CallFromPesFrame<void>(s, pes_fn_140A76270, command + kCommandRest);
  At<uint32_t>(state + kStateOf) = At<uint32_t>(input + kInputOf);
  At<Vec3>(state + kStateTarget) = to;
}

void PickASide(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  const uint64_t teams = At<uint64_t>(entry + 0x28);
  const uint64_t state = s.gpr[RCX], command = s.gpr[RDX], record = s.gpr[R8], input = s.gpr[R9];
  s.gpr[RSP] = entry - kFrame;
  Step(s, state, command, record, input, teams);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(1405BA100, PickASide, {s.gpr[RCX], 0x3C}, {s.gpr[RDX] + kCommandPoint, 12}, {s.gpr[RDX] + kCommandRest, 0x20})
