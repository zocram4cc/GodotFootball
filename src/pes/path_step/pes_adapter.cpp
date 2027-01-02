// Between PES's match and step.hpp (0x140A76920).
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "step.hpp"

#define PES_FUNCTIONS(X)                                                                                                                     \
  X(141E532D0) X(140A6E540) X(14042D470) X(140439E50) X(1404A53E0) X(1404583B0) X(140439EF0) X(14043A0A0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0xB8;  // PES's stack below its caller's
// Lent to callees, from the stack pointer at entry: the velocity's way in the caller's room, the way to the point where the sixth argument was.
constexpr uint64_t kVelocityWay = 0x08, kPointWay = 0x30;
constexpr uint64_t kArgOffset = 0x28, kArgReach = 0x30;
// The way: which point he is at, how many, the points, and the leg with its last points.
constexpr uint64_t kWayIndex = 0x03, kWayCount = 0x04, kWayFirst = 0x08, kWayPoints = 0x18, kWayLeg = 0x108, kWayLegEnds = 0x109;
constexpr uint64_t kAskClip = 0x00, kAskMotion = 0x08, kAskFlag2C = 0x2C;
constexpr uint64_t kClipMotion = 0x01, kMotionAction = 0x5D0, kMotionWalk = 0x5E0, kMotionStep = 0x608;

struct Vec {
  float x, y, z;
};

class Way {
 public:
  Way(PesState& s, uint64_t entry)
      : s_(s), way_(s.gpr[RCX]), ask_(s.gpr[RDX]), at_(s.gpr[R8]), velocity_(s.gpr[R9]), entry_(entry),
        offset_(At<uint64_t>(entry + kArgOffset)), reach_(At<float>(At<uint64_t>(entry + kArgReach))) {}

  float AskedReach() const { return reach_; }
  int Count() const { return At<uint8_t>(way_ + kWayCount); }
  int Index() const { return At<uint8_t>(way_ + kWayIndex); }
  bool HasClip() const { return At<uint64_t>(ask_ + kAskClip) != 0; }
  bool IsClipOfKind6E540() {
    return Ask<bool>(pes_fn_140A6E540, int(At<int8_t>(At<uint64_t>(ask_ + kAskClip) + kClipMotion)));
  }
  float PaceByPes() {
    const Vec& v = At<Vec>(velocity_);
    return Ask<float>(pes_fn_14042D470, std::sqrt(v.z * v.z + v.x * v.x));
  }
  float PaceKmh() {
    const float x = At<Vec>(velocity_).x, z = At<Vec>(velocity_).z;
    const float hour = Ask<float>(pes_fn_141E532D0) * 60.0f * 60.0f / 1000.0f;
    return hour * std::sqrt(z * z + x * x);
  }
  float DistanceToPoint() const {
    const Vec& at = At<Vec>(at_);
    const Vec& point = At<Vec>(Point());
    const float x = at.x - point.x, z = at.z - point.z;
    return std::sqrt(z * z + x * x);
  }
  void MovesOn() {
    const uint8_t index = uint8_t(Index() + 1);
    const uint8_t leg = At<uint8_t>(way_ + kWayLeg);
    At<uint8_t>(way_ + kWayIndex) = index;
    if (At<uint8_t>(way_ + kWayLegEnds + leg) < index) At<uint8_t>(way_ + kWayLeg) = uint8_t(leg + 1);
  }
  float TurnedFromThePoint() {
    const uint64_t to_point = Ask<uint64_t>(pes_fn_140439E50, entry_ + kPointWay, at_, Point());
    const uint64_t heading = Ask<uint64_t>(pes_fn_1404A53E0, entry_ + kVelocityWay, velocity_);
    return Ask<float>(pes_fn_1404583B0, heading, to_point);
  }
  int Action() const { return At<int32_t>(Motion() + kMotionAction); }
  bool IsWalkOfKind6E540() { return Ask<bool>(pes_fn_140A6E540, At<int32_t>(Motion() + kMotionWalk)); }
  uint8_t Flag2C() const { return At<uint8_t>(ask_ + kAskFlag2C); }
  uint32_t Step608() const { return At<uint32_t>(Motion() + kMotionStep); }
  float SquaredWithOffset() const {
    const Vec& at = At<Vec>(at_);
    const Vec& off = At<Vec>(offset_);
    const Vec& point = At<Vec>(Point());
    const float x = at.x + off.x - point.x, z = off.z + at.z - point.z;
    return z * z + x * x;
  }
  float Speed() const {
    const Vec& v = At<Vec>(velocity_);
    return std::sqrt(v.y * v.y + v.x * v.x + v.z * v.z);
  }
  float TicksPerSecond() { return Ask<float>(pes_fn_141E532D0); }

  float SegmentInto() { return Angle(PointAt(uint8_t(Index() - 1)), PointAt(uint8_t(Index()))); }
  float SegmentOutOf() {
    const uint64_t next = PointAt(uint8_t(Index() + 1));
    return Angle(PointAt(uint8_t(Index())), next);
  }
  float WayToPoint() { return Angle(at_, PointAt(uint8_t(Index()))); }
  float WayToNextPoint() { return Angle(at_, PointAt(uint8_t(Index() + 1))); }
  float Difference(float from, float to) { return Ask<float>(pes_fn_14043A0A0, from, to); }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  uint64_t Motion() const { return At<uint64_t>(ask_ + kAskMotion); }
  uint64_t Point() const { return Count() != 0 ? way_ + kWayPoints + uint64_t(Index()) * sizeof(Vec) : way_ + kWayFirst; }
  // A point by number; 255 stands for the last.
  uint64_t PointAt(uint8_t index) const {
    const int64_t which = index == 255 ? Count() - 1 : index;
    return way_ + kWayPoints + uint64_t(which * int64_t(sizeof(Vec)));
  }
  float Angle(uint64_t from, uint64_t to) { return Ask<float>(pes_fn_140439EF0, from, to); }

  PesState& s_;
  const uint64_t way_, ask_, at_, velocity_, entry_, offset_;
  const float reach_;
};

// (his way, who walks it, where he is, his velocity, his offset, the asked reach) -> whether the way is done
void HasHeArrived(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Way way(s, entry);
  s.gpr[RSP] = entry - kFrame;
  const bool arrived = pes::path_step::HasArrived(way);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = arrived;
}

}  // namespace

PES_REPLACE_ANSWERS(140A76920, HasHeArrived, 1, {s.gpr[RCX] + kWayIndex, 1}, {s.gpr[RCX] + kWayLeg, 1})
