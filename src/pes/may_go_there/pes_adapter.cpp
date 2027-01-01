// Between PES's match and may.hpp: 0x1405A6DE0, (the think, a player, the point, a percent, four bytes) -> yes or no.
#include <cmath>
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "may.hpp"

#define PES_FUNCTIONS(X)                                                                                                    \
  X(140593BD0) X(140A48A10) X(140A48A30) X(1405976D0) X(140596560) X(140439EF0) X(141E532D0) X(140A6C6D0) X(1404C8DC0)      \
  X(140458740) X(14043A0A0) X(14069CD40)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0xE8;
// Below its stack pointer at entry, but for the number it keeps in its caller's room.
constexpr uint64_t kSpeedBelow = 0xA8, kAimBelow = 0xA0, kMatchBelow = 0x98, kVectorBelow = 0x88, kHeadingAbove = 0x20;
constexpr uint64_t kAnalysisTarget = 0x2482C, kTeamHeading = 0x250, kMatchOnPitch = 0x1748;
constexpr uint64_t kFlagsBase = 0xC48, kFlagsFrom = 0x3FB8;

class Man {
 public:
  Man(PesState& s, uint64_t entry)
      : s_(s), entry_(entry), think_(s.gpr[RCX]), player_(s.gpr[RDX]), point_(s.gpr[R8]), side_(uint32_t(s.gpr[RDX]) - kTeamSize < uint32_t(kTeamSize)) {}

  bool UnknownGate() { return Ask<uint8_t>(pes_fn_140593BD0, think_, player_) != 0; }
  void Look() { motion_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), player_); }
  float SquaredToThePoint() const {
    const Vec3& his = Position();
    const float x = his.x - Point().x, z = his.z - Point().z;
    return z * z + x * x;
  }
  void LookAtHisTeam() {
    float heading = At<float>(Ask<uint64_t>(pes_fn_140A48A30, Main(), side_) + kTeamHeading);
    At<Vec3>(entry_ - kVectorBelow) = Vec3{};
    if (0 > heading) heading += 360;
    else if (!(heading < 360)) heading -= 360;
    At<float>(entry_ + kHeadingAbove) = heading;
  }
  bool UnknownOfThePoint(float number) {
    return Ask<uint8_t>(pes_fn_1405976D0, think_, player_, PositionAt(), point_, entry_ + kHeadingAbove, number, entry_ - kVectorBelow) != 0;
  }
  void TakeThePoint() {
    At<Vec3>(entry_ - kVectorBelow) = Point();
    Ask<void>(pes_fn_140596560, think_, player_, entry_ - kVectorBelow, -1.0f);
  }
  float BearingOfThePoint() { return Ask<float>(pes_fn_140439EF0, PositionAt(), point_); }
  float Speed(float speed_made_of) {
    const uint64_t motion = Ask<uint64_t>(pes_fn_140A48A10, Main(), player_);
    const float a_tick = speed_made_of / Ask<float>(pes_fn_141E532D0);
    const Vec3& v = At<Vec3>(Ask<uint64_t>(pes_fn_140A6C6D0, motion, entry_ - kMatchBelow, a_tick));
    return std::sqrt(v.z * v.z + v.x * v.x);
  }
  float UnknownSpeed(float number) { return Ask<float>(pes_fn_1404C8DC0, number); }
  float OffHisRun(float speed_made_of, float bearing) {
    const uint64_t motion = Ask<uint64_t>(pes_fn_140A48A10, Main(), player_);
    const float a_tick = speed_made_of / Ask<float>(pes_fn_141E532D0);
    const float run = Ask<float>(pes_fn_140458740, motion, a_tick);
    return Ask<float>(pes_fn_14043A0A0, run, bearing);
  }

  void LookForOpponents(float speed) {
    aim_ = At<uint64_t>(think_ + kTeamsAnalysis) + kAnalysisTarget;
    At<uint64_t>(entry_ - kAimBelow) = aim_;
    At<float>(entry_ - kSpeedBelow) = speed;
    At<uint64_t>(entry_ - kMatchBelow) = At<uint64_t>(Main() + kMainMatch);
  }
  bool IsAnOpponentToReckonWith(int nth) {
    const uint32_t other = side_ ^ 1;
    const uint32_t him = other * kTeamSize + nth;
    if (him >= uint32_t(kPlayers)) return false;
    if (At<uint8_t>(At<uint64_t>(entry_ - kMatchBelow) + him + kMatchOnPitch) == 0) return false;
    const uint64_t flags = Ask<uint64_t>(pes_fn_140A48A30, Main(), other) + kFlagsBase;
    // PES reads the eleventh's place for a twelfth that never comes.
    if (At<uint32_t>(flags + (nth < kTeamSize ? kFlagsFrom + 4 * nth : kFlagsFrom)) == 0) return false;
    opponent_ = him;
    return true;
  }
  float OpponentOffThePoint(float bearing) {
    motion_of_opponent_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), opponent_);
    const float his = Ask<float>(pes_fn_140439EF0, PositionAt(), motion_of_opponent_ + kMotionPosition);
    return Ask<float>(pes_fn_14043A0A0, bearing, his);
  }
  float OpponentAcross() const { return Point().z - At<Vec3>(motion_of_opponent_ + kMotionPosition).z; }
  float OpponentCutsItOff() {
    return Ask<float>(pes_fn_14069CD40, aim_, entry_ - kVectorBelow, PositionAt(), motion_of_opponent_ + kMotionPosition,
                      entry_ - kSpeedBelow, 1);
  }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  const Vec3& Point() const { return At<Vec3>(point_); }
  uint64_t PositionAt() const { return motion_ + kMotionPosition; }
  const Vec3& Position() const { return At<Vec3>(PositionAt()); }

  PesState& s_;
  const uint64_t entry_, think_, player_, point_;
  const uint32_t side_;
  uint64_t motion_ = 0, motion_of_opponent_ = 0, aim_ = 0;
  uint32_t opponent_ = 0;
};

void MayHeGoThere(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  const uint8_t percent = uint8_t(s.gpr[R9]);
  const uint8_t one = At<uint8_t>(entry + 0x28), wide = At<uint8_t>(entry + 0x30), other = At<uint8_t>(entry + 0x38),
                never = At<uint8_t>(entry + 0x40);
  Man he(s, entry);
  s.gpr[RSP] = entry - kFrame;
  const bool may = pes::may_go_there::MayGoThere(he, percent, one, wide, other, never);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = may;
}

}  // namespace

PES_REPLACE_ANSWERS(1405A6DE0, MayHeGoThere, 1)
