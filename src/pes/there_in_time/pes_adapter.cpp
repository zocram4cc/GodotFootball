// Between PES's match and time.hpp: is a man at a ball's place in time (0x140676B50).
#include <bit>
#include <cstdint>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "time.hpp"

#define PES_FUNCTIONS(X) X(140A57710) X(1404583B0) X(140439F50) X(140481B00) X(140A8F7C0) X(1406B9270) X(141E532D0) X(1406B3D60)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0xD8;  // PES's stack below its caller's: what it calls runs there
// Where on it (and in its caller's room above) PES keeps what it lends out.
constexpr uint64_t kSeconds = 0x50, kPlace = 0x60, kPlaceToo = 0x70, kBearing = 0xF0;
constexpr uint64_t kRecordMotion = 0x00, kRecordCard = 0x08, kRecordClock = 0x10, kRecordSide = 0x40, kRecordBall = 0x58, kRecordWord = 0x60;
constexpr uint64_t kMotionFacing = 0x554, kMotionAt = 0x55C, kMotionAction = 0x5D0;
constexpr uint64_t kCardReachPercent = 0x12A7, kCardOffsetX = 0x12BC, kCardOffsetZ = 0x12C4;

template <typename Result = void, typename... Arguments>
Result Ask(PesState& s, void (*function)(PesState&), Arguments... arguments) {
  return CallFromPesFrame<Result>(s, function, arguments...);
}

// (-, the record, who, the place, its bearing*, its squared distance*, a word*, the ticks there are*, the ticks to spare*, extra) -> whether
void InTime(PesState& s) {
  namespace time = pes::there_in_time;
  // PES keeps two of its numbers in writable memory, so they are read there.
  time::Numbers n = time::kPes;
  n.turned_within = At<float>(0x143449FA0), n.angle_within = At<float>(0x143449FA4);
  const uint64_t entry = s.gpr[RSP], record = s.gpr[RDX], who = s.gpr[R8], place = s.gpr[R9], stack = entry - kFrame;
  const uint64_t heading = At<uint64_t>(entry + 0x28), squared = At<uint64_t>(entry + 0x30), word = At<uint64_t>(entry + 0x38),
                 ticks_there = At<uint64_t>(entry + 0x40), to_spare = At<uint64_t>(entry + 0x48);
  if (!who) {
    At<int32_t>(to_spare) = 0;
    s.gpr[RAX] = 1;
    return;
  }
  const bool extra = At<uint8_t>(entry + 0x50) != 0;
  s.gpr[RSP] = stack;
  const uint64_t motion = At<uint64_t>(record + kRecordMotion), card = At<uint64_t>(record + kRecordCard), clock = At<uint64_t>(record + kRecordClock),
                 side = At<uint64_t>(record + kRecordSide), ball = At<uint64_t>(record + kRecordBall);
  Vec3& at = At<Vec3>(stack + kPlace);
  at = At<Vec3>(place);
  const float height = At<float>(place + 4);
  const bool other_action = At<int32_t>(motion + kMotionAction) != n.action_left_out;

  bool answer = false;
  if (other_action && n.turned_within > At<float>(squared) &&
      Ask<float>(s, pes_fn_1404583B0, motion + kMotionFacing, Ask<uint64_t>(s, pes_fn_140A57710, ball)) > n.facing_away_deg) {
    const float aim = Ask<float>(s, pes_fn_140439F50, side, At<uint32_t>(record + kRecordWord));
    if (n.aim_within_deg > Ask<float>(s, pes_fn_140481B00, motion + kMotionFacing, aim))
      answer = float(At<uint8_t>(card + kCardReachPercent)) / 100.0f > height;
  }
  if (!answer) {
    float reach = time::ReachFor(height, other_action && extra, n);
    if (n.angle_within > At<float>(squared))
      reach *= time::ShareByAngle(Ask<float>(s, pes_fn_1404583B0, Ask<uint64_t>(s, pes_fn_140A57710, ball), heading), n);
    if (At<float>(squared) > reach * reach) {
      const auto wrap = [](float d) { return 0 > d ? d + 360.0f : !(d < 360.0f) ? d - 360.0f : d; };
      At<float>(stack + kBearing) = wrap(wrap(At<float>(heading) + 180.0f));
      Ask(s, pes_fn_140A8F7C0, stack + kPlace, stack + kBearing, reach);
    }
    At<Vec3>(stack + kPlaceToo) = at;
    At<uint8_t>(stack + kBearing) = 0;
    At<int32_t>(stack + kSeconds) = 0;
    int travel = 0;
    if (Ask<bool>(s, pes_fn_1406B9270, who, stack + kSeconds, stack + kBearing, At<uint32_t>(word), stack + kPlaceToo, 0, 0, 2, uint64_t(0))) {
      travel = int(Ask<float>(s, pes_fn_141E532D0) * At<float>(stack + kSeconds));
      if (travel < 0) travel = 1;
    }
    const float x = At<float>(place) - (At<float>(motion + kMotionAt) + At<float>(card + kCardOffsetX));
    const float z = At<float>(place + 8) - (At<float>(motion + kMotionAt + 8) + At<float>(card + kCardOffsetZ));
    if (n.there_already_squared > z * z + x * x) travel = 0;
    At<int32_t>(to_spare) = At<int32_t>(ticks_there) - travel;
    const int least = int(Ask<uint16_t>(s, pes_fn_1406B3D60, who, extra ? 7 : 13, 0)) * 60 / 100;
    const uint16_t now = At<uint16_t>(clock + 0x1C);
    if ((now != 0 && now > At<uint16_t>(clock + 0x1A)) || At<int32_t>(ticks_there) >= least) answer = At<int32_t>(to_spare) >= 0;
  }
  s.gpr[RSP] = entry;
  s.gpr[RAX] = answer;
}

}  // namespace

PES_REPLACE_ANSWERS(140676B50, InTime, 1, {*reinterpret_cast<const uint64_t*>(s.gpr[4] + 0x48), 4})
