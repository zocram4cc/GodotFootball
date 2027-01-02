// Between PES's match and path.hpp: the next points of a turning way (0x1405BA6B0).
#include <bit>
#include <cstdint>
#include <cmath>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "path.hpp"

#define PES_FUNCTIONS(X) X(140A48A10) X(140439E50) X(1405BB170) X(14043A0A0) X(1404B6390) X(1405BBAB0) X(140A48A30) X(140A627E0) X(1405AEF10) X(140A8F7C0) X(140A90FD0) X(140A929F0) X(1404BEF30) X(140A92C80) X(140591A10) X(1405BC000) X(1405BBE60) X(1405B8DC0) X(140A76270) X(1405BC0C0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x1D8;  // PES's stack below its caller's: what it calls runs there
// Where on it PES keeps what it lends out.
constexpr uint64_t kHeading = 0x40, kScratch = 0x44, kAimBearing = 0x48, kA = 0x58, kB = 0x68, kC = 0x80, kD = 0xA8, kE = 0xB8, kPoints = 0xC8;
constexpr uint64_t kPoint = 0x0C;
// The way's record (out), the path (arg 2), the wish (r8) and the state (r9).
constexpr uint64_t kOutOne = 0x08, kOutFirst = 0x0C, kOutTurn = 0x20, kOutMark = 0x28, kOutEnd = 0x30, kPathEnd = 0x20, kPathStop = 0x68;
constexpr uint64_t kWishKind = 0x00, kWishTurn = 0x04, kWishMan = 0x08, kWishHas = 0x0C, kWishAim = 0x10, kWishShift = 0x28, kWishReach = 0x38,
                   kWishTurnedBy = 0x3C, kWishHeading = 0x44, kWishWanted = 0x48, kWishLast = 0x4C, kWishFrom = 0x64, kWishTo = 0x70;
constexpr uint64_t kStateMan = 0x00, kStateHim = 0x04, kStateAim = 0x08, kStateTurn = 0x14, kStateStill = 0x24, kStateRadiusX = 0x28,
                   kStateRadiusZ = 0x2C, kStateNone = 0x2C, kStateFull = 0x38, kStateMayKeep = 0x3C, kStateMayNot = 0x3D;
constexpr uint64_t kTeamFlag = 0x255, kTeamMan = 0x78, kMotionAt = 0x55C;

class Way {
 public:
  Way(PesState& s, uint64_t entry)
      : s_(s), stack_(entry - kFrame), out_(s.gpr[RCX]), path_(s.gpr[RDX]), wish_(s.gpr[R8]), state_(s.gpr[R9]),
        fifth_(At<uint64_t>(entry + 0x28)), sixth_(At<uint64_t>(entry + 0x30)) {}

  void Begin() {
    At<int32_t>(out_ + kOutOne) = 1;
    man_ = At<uint32_t>(state_ + kStateHim);
    at_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), man_) + kMotionAt;
  }
  float Heading() const { return At<float>(wish_ + kWishHeading); }
  float WantedHeading() const { return At<float>(wish_ + kWishWanted); }
  void SetTurn(float turn) { At<float>(out_ + kOutTurn) = turn; }
  float LastTurn() const { return At<float>(wish_ + kWishTurn); }
  bool MayKeepLastTurn() const {
    return At<uint8_t>(state_ + kStateMayKeep) && !At<uint8_t>(state_ + kStateMayNot) && At<int32_t>(wish_ + kWishMan) == At<int32_t>(state_ + kStateMan) &&
           At<int32_t>(wish_ + kWishKind) == 1 && At<uint8_t>(wish_ + kWishHas);
  }
  bool AimIsOnTheTurningSide(float turn) {
    const float to_wish = At<float>(Ask<uint64_t>(pes_fn_140439E50, stack_ + kScratch, state_ + kStateAim, wish_ + kWishAim));
    using pes::turning_path::SignOf;
    if (SignOf(Ask<float>(pes_fn_1405BB170, wish_ + kWishHeading, to_wish)) != turn) return false;
    const float to_aim = At<float>(Ask<uint64_t>(pes_fn_140439E50, stack_ + kScratch, at_, state_ + kStateAim));
    const float first = SignOf(Ask<float>(pes_fn_14043A0A0, to_aim, to_wish));
    return first == SignOf(Ask<float>(pes_fn_1404B6390, to_aim, wish_ + kWishWanted));
  }
  float TurnStep() {
    step_ = Ask<float>(pes_fn_1405BBAB0, out_, wish_, state_, fifth_, sixth_, man_, 1, 0.0f);
    return step_;
  }
  void LookAtTheSide() {
    Ask(pes_fn_140439E50, stack_ + kAimBearing, wish_ + kWishTo, wish_ + kWishFrom);
    const int side = int32_t(man_) >= kTeamSize && int32_t(man_) < kPlayers;
    team_ = Ask<uint64_t>(pes_fn_140A48A30, Main(), side);
    marked_ = Ask<uint32_t>(pes_fn_140A627E0, fifth_, 0);
    if (marked_ > uint32_t(kPlayers - 1)) marked_ = At<uint32_t>(team_ + kTeamMan);
    At<float>(stack_ + kHeading) = 0;
  }
  bool HasAMarkedMan() const { return At<uint32_t>(state_ + kStateMan) <= uint32_t(kPlayers - 1); }
  bool IsLastPoint() const { return At<uint8_t>(wish_ + kWishLast) != 0; }
  float QuickestTurn() { return Ask<float>(pes_fn_1405AEF10, wish_ + kWishHeading, wish_ + kWishWanted); }
  bool StateIsOne() const { return At<int32_t>(wish_ + kWishKind) == 1; }
  bool AimIsNearHisLine(const pes::turning_path::Numbers& n) {
    const Vec3 at = At<Vec3>(at_);
    At<Vec3>(stack_ + kA) = at;
    At<Vec3>(stack_ + kB) = at;
    Ask(pes_fn_140A8F7C0, stack_ + kA, stack_ + kAimBearing, n.line_m);
    Ask(pes_fn_140A8F7C0, stack_ + kB, stack_ + kAimBearing, -n.line_m);
    Ask(pes_fn_140A90FD0, stack_ + kC, stack_ + kA, stack_ + kB, state_ + kStateAim);
    const Vec3 &near = At<Vec3>(stack_ + kC), &aim = At<Vec3>(state_ + kStateAim), &now = At<Vec3>(at_);
    if (!(near.y >= 0)) return false;
    const float ax = aim.x - near.x, az = aim.z - near.z, hx = now.x - near.x, hz = now.z - near.z;
    return pes::turning_path::NearSquared(std::sqrt(hz * hz + hx * hx), n) > az * az + ax * ax;
  }
  bool IsTheSidesFlaggedCase() const { return At<uint8_t>(team_ + kTeamFlag) && marked_ == At<uint32_t>(state_ + kStateMan); }
  float DistanceToAim() const {
    const Vec3 &aim = At<Vec3>(state_ + kStateAim), &now = At<Vec3>(at_);
    const float x = aim.x - now.x, z = aim.z - now.z;
    return std::sqrt(z * z + x * x);
  }
  float FullWithin() const { return At<float>(state_ + kStateFull); }
  float NoneBeyond() const { return At<float>(state_ + kStateNone); }
  void TurnFromHisLine(float by) { Turned(Ask<uint64_t>(pes_fn_140A929F0, stack_ + kScratch, stack_ + kAimBearing, state_ + kStateTurn, by)); }
  void TurnTowardTheWanted(float by) { Turned(Ask<uint64_t>(pes_fn_140A929F0, stack_ + kScratch, wish_ + kWishHeading, wish_ + kWishWanted, by)); }

  void ClearPoints() {
    for (int i = 0; i < 4; ++i) At<Vec3>(stack_ + kPoints + i * kPoint) = {0, 0, 0};
    At<Vec3>(stack_ + kPoints) = At<Vec3>(at_);
  }
  void PutFirstPoint(float long_line) {
    const uint64_t first = Point(1);
    if (At<uint32_t>(state_ + kStateMan) > uint32_t(kPlayers - 1)) {
      PutOnTheEllipse(stack_ + kHeading, first);
      return;
    }
    const Vec3 to = At<Vec3>(wish_ + kWishTo);
    At<Vec3>(stack_ + kD) = to;
    At<Vec3>(stack_ + kC) = to;
    Ask(pes_fn_140A8F7C0, stack_ + kD, stack_ + kHeading, long_line);
    Ask(pes_fn_140A8F7C0, stack_ + kC, stack_ + kHeading, -long_line);
    Ask(pes_fn_140A90FD0, stack_ + kB, stack_ + kD, stack_ + kC, state_ + kStateAim);
    const Vec3 &near = At<Vec3>(stack_ + kB), &aim = At<Vec3>(state_ + kStateAim);
    if (!(near.y >= 0)) {
      Ask(pes_fn_1405BC000, first, state_, stack_ + kHeading, wish_ + kWishShift, sixth_);
      return;
    }
    const float x = aim.x - near.x, z = aim.z - near.z, reach = At<float>(wish_ + kWishReach);
    At<Vec3>(stack_ + kA) = near;
    Ask(pes_fn_140A8F7C0, stack_ + kA, stack_ + kHeading, std::sqrt(reach * reach - (z * z + x * x)));
    At<Vec3>(first) = At<Vec3>(stack_ + kA);
  }
  bool FirstPointEndsIt() { return Ask<bool>(pes_fn_1405BBE60, path_, wish_, state_, fifth_, Point(1)); }
  void AdjustFirstPoint() { Ask(pes_fn_1405B8DC0, Point(1), wish_, state_, fifth_); }
  void CountPoint() { ++points_; }
  float NextHeading() const { return At<float>(stack_ + kHeading); }
  void TurnOn() {
    const float step = Ask<float>(pes_fn_1405BBAB0, out_, wish_, state_, fifth_, sixth_, man_, 0, NextHeading());
    Turned(Ask<uint64_t>(pes_fn_140A929F0, stack_ + kE, stack_ + kHeading, wish_ + kWishWanted, step));
  }
  void PutEndPoint() { PutOnTheEllipse(wish_ + kWishWanted, path_ + kPathEnd); }
  void CloseWith(const pes::turning_path::Numbers& n) {
    At<Vec3>(Point(points_)) = At<Vec3>(path_ + kPathEnd);
    At<Vec3>(out_ + kOutFirst) = At<Vec3>(Point(1));
    At<int32_t>(out_ + kOutMark) = At<int32_t>(state_ + kStateMan);
    At<Vec3>(out_ + kOutEnd) = At<Vec3>(path_ + kPathEnd);
    if (n.heading_reached > std::fabs(At<float>(state_ + kStateStill)) && IsLastPoint()) {
      const Vec3 &now = At<Vec3>(at_), &first = At<Vec3>(out_ + kOutFirst);
      const float x = now.x - first.x, z = now.z - first.z;
      if (n.stops_within_squared > z * z + x * x) {
        At<Vec3>(path_ + kPathEnd) = now;
        At<Vec3>(out_ + kOutFirst) = At<Vec3>(path_ + kPathEnd);
        At<Vec3>(out_ + kOutEnd) = At<Vec3>(path_ + kPathEnd);
        Ask(pes_fn_140A76270, path_ + kPathStop);
        return;
      }
    }
    Ask(pes_fn_1405BC0C0, path_, stack_ + kPoints, points_ + 1);
  }

 private:
  uint64_t Point(int i) const { return stack_ + kPoints + uint64_t(i) * kPoint; }
  void Turned(uint64_t heading) { At<float>(stack_ + kHeading) = At<float>(heading); }
  // A point on the state's ellipse at a heading, turned and shifted as the wish says.
  void PutOnTheEllipse(uint64_t heading, uint64_t into) {
    Ask(pes_fn_1404BEF30, heading, stack_ + kScratch, wish_ + kWishTurnedBy);
    const float angle = At<float>(stack_ + kScratch);
    const float x = Ask<float>(pes_fn_140A92C80, angle, At<float>(state_ + kStateRadiusX));
    Vec3& point = At<Vec3>(into);
    point.x = x, point.y = 0;
    point.z = Ask<float>(pes_fn_140A92C80, angle + 90.0f, At<float>(state_ + kStateRadiusZ));
    Ask(pes_fn_140591A10, into, wish_ + kWishTurnedBy);
    const Vec3& shift = At<Vec3>(wish_ + kWishShift);
    point.x = shift.x + point.x, point.y = shift.y + point.y, point.z = shift.z + point.z;
  }
  template <typename Result = void, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }

  PesState& s_;
  const uint64_t stack_, out_, path_, wish_, state_, fifth_, sixth_;
  uint64_t at_ = 0, team_ = 0;
  uint32_t man_ = 0, marked_ = 0;
  float step_ = 0;
  int points_ = 1;
};

// (the way's record, the path, the wish, the state, -, -)
void Lay(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Way way(s, entry);
  s.gpr[RSP] = entry - kFrame;
  pes::turning_path::Lay(way);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(1405BA6B0, Lay, {s.gpr[RCX], 0x3C}, {s.gpr[RDX], 0x70})
