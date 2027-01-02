// Between PES's match and threat.hpp: how much the listed men stand in the way of a course (0x14212E490).
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "threat.hpp"

#define PES_FUNCTIONS(X) X(140A48A10) X(140474C40) X(140A8F890) X(140A91120) X(140A8F7C0) X(140A8F860) X(14043A0A0) X(140A638C0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x108;  // PES's stack below its caller's: what it calls runs there
// Where on it (and in its caller's room above) PES keeps what it lends out.
constexpr uint64_t kBearing = 0x20, kOtherBearing = 0x24, kPlace = 0x30, kScratch = 0x110, kAlong = 0x130;
constexpr uint64_t kRecordMan = 0x00, kRecordTeams = 0x08, kRecordOptions = 0x20, kOptionsWeighAngle = 0x6C, kMotionFacing = 0x554;
constexpr uint64_t kEach = 0x30, kEachMan = 0x04, kEachMoving = 0x08, kEachTime = 0x0C, kEachPlace = 0x18, kEachPathEnd = 0x24, kEachRadius = 0x30;

template <typename Result = void, typename... Arguments>
Result Ask(PesState& s, void (*function)(PesState&), Arguments... arguments) {
  return CallFromPesFrame<Result>(s, function, arguments...);
}

// (the record, from, to, -, the list of men) -> the sum, in xmm0
void Sum(PesState& s) {
  namespace ct = pes::course_threat;
  const ct::Numbers& n = ct::kPes;
  const uint64_t entry = s.gpr[RSP], record = s.gpr[RCX], from = s.gpr[RDX], to = s.gpr[R8];
  const uint64_t stack = entry - kFrame, list = At<uint64_t>(entry + 0x28);
  s.gpr[RSP] = stack;
  const uint64_t motion = Ask<uint64_t>(s, pes_fn_140A48A10, Main(), At<uint32_t>(At<uint64_t>(record + kRecordMan)));
  const float bearing = At<float>(Ask<uint64_t>(s, pes_fn_140474C40, from, stack + kScratch, to));
  float sum = 0;
  for (uint32_t i = 0; i < At<uint32_t>(list); ++i) {
    const uint64_t each = list + uint64_t(i) * kEach;
    const uint32_t man = At<uint32_t>(each + kEachMan);
    if (man > uint32_t(kPlayers - 1)) continue;
    const float radius = At<float>(each + kEachRadius);
    float reach = std::max(n.least_reach_m, radius * n.reach_of_radius);
    reach *= reach;
    const uint64_t his_place = each + kEachPlace;
    if (Ask<float>(s, pes_fn_140A8F890, to, his_place) > reach) continue;
    Vec3& place = At<Vec3>(stack + kPlace);
    place = At<Vec3>(his_place);
    if (At<float>(each + kEachMoving) > n.not_moving) {
      At<float>(stack + kAlong) = 0;
      if (Ask<bool>(s, pes_fn_140A91120, stack + kAlong, his_place, each + kEachPathEnd, to)) {
        float t = At<float>(stack + kAlong);
        if (t > 1) t = 1;
        else if (0 > t) t = 0;
        const Vec3 &a = At<Vec3>(his_place), &b = At<Vec3>(each + kEachPathEnd);
        place = {(b.x - a.x) * t + a.x, (b.y - a.y) * t + a.y, (b.z - a.z) * t + a.z};
      }
    }
    const Vec3& start = At<Vec3>(from);
    const float x = place.x - start.x, y = place.y - start.y, z = place.z - start.z;
    if (n.at_the_start_squared > y * y + x * x + z * z) {
      Ask(s, pes_fn_140474C40, from, stack + kScratch, stack + kPlace);
      place = start;
      Ask(s, pes_fn_140A8F7C0, stack + kPlace, stack + kScratch, n.pushed_to_m);
    }
    const float miss = Ask<float>(s, pes_fn_140A8F860, to, stack + kPlace);
    const float closeness = ct::Closeness(radius, miss, At<float>(each + kEachTime));
    float by_angle = 1;
    if (At<uint8_t>(At<uint64_t>(record + kRecordOptions) + kOptionsWeighAngle)) {
      const float to_him = At<float>(Ask<uint64_t>(s, pes_fn_140474C40, from, stack + kOtherBearing, his_place));
      float turned = to_him;
      if (0 > turned) turned += 360.0f;
      else if (!(turned < 360.0f)) turned -= 360.0f;
      turned -= At<float>(motion + kMotionFacing);
      if (std::fabs(turned) > 180.0f) turned -= (0 <= turned ? 1.0f : -1.0f) * 360.0f;
      const float course_off = std::fabs(Ask<float>(s, pes_fn_14043A0A0, bearing, to_him));
      by_angle = ct::ByAngle(std::fabs(turned), course_off);
    }
    const bool keeper = Ask<bool>(s, pes_fn_140A638C0, At<uint64_t>(record + kRecordTeams), At<uint32_t>(each + kEachMan));
    sum += by_angle * closeness * (keeper ? n.goalkeeper : 1.0f);
  }
  s.gpr[RSP] = entry;
  s.xmm[0][0] = std::bit_cast<uint32_t>(sum), s.xmm[0][1] = 0;
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(14212E490, Sum, {s.gpr[4] + 0x28, 4})  // the list argument's place, lent out
