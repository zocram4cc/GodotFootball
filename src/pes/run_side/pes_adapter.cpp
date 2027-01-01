// Between PES's match and run_side.hpp (0x140595260).
#include <cmath>
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "run_side.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A489F0) X(140A580A0) X(140A4C9A0) X(140596C30) X(140599E90) X(141E532D0) X(140A48A10) X(140A92D40) \
  X(14043A0A0) X(140A4C720)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0xB8, kTeamWordOfTheMan = 0xA2A0, kTeamHeading = 0x250, kTeamForward = 0x254;
constexpr float kDegreesPerRadian = 57.2957763671875f, kTwoPi = 6.2831854820251465f;

class Him {
 public:
  Him(PesState& s, uint64_t ai, uint32_t man, uint64_t first, uint64_t second)
      : s_(s), ai_(ai), man_(man), side_(uint32_t(SideOf(man))), first_(first), second_(second), team_(Team()) {}

  bool HasTheWord(int from, int to) const {
    const uint32_t nth = man_ <= 21 ? man_ % kTeamSize : 0;
    return uint32_t(At<int32_t>(team_ + kTeamWordOfTheMan + 4 * nth) - from) <= uint32_t(to - from);
  }
  bool IsInStateOne() {
    return Call<uint8_t>(s_, pes_fn_140A580A0, Call<uint64_t>(s_, pes_fn_140A489F0, Main(), man_)) == 1;
  }
  bool IsTheBallOnAFlank(float metres) { return Call<bool>(s_, pes_fn_140A4C9A0, ai_, man_, metres); }  // INF
  void LooksAhead(float seconds) {
    Call(s_, pes_fn_140596C30, AddressOf(target_), ai_, man_);
    heading_ = At<float>(Team() + kTeamHeading);
    line_ = Call<float>(s_, pes_fn_140599E90, ai_, side_, man_, 0);
    const uint32_t ticks = uint32_t(int64_t(Call<float>(s_, pes_fn_141E532D0) * seconds + 0.5f));
    const uint64_t motion = Call<uint64_t>(s_, pes_fn_140A48A10, Main(), man_);
    const float t = float(ticks);
    const Vec3 &at = At<Vec3>(motion + kMotionPosition), &v = At<Vec3>(motion + kMotionVelocity);
    x_ = t * v.x + at.x, z_ = t * v.z + at.z;
    bearing_ = Bearing(target_);
    way_ = At<uint8_t>(Team() + kTeamForward);
  }
  float DegreesOffTheAttack() { return Apart(heading_, bearing_); }
  bool IsAtTheLine(float metres) { return Call<bool>(s_, pes_fn_140A4C720, line_, x_, way_, metres); }  // INF
  bool IsTheFirstNearerByDirection() {  // or as near; PES takes both bearings before it compares
    const float to_first = Bearing(At<Vec3>(first_)), to_second = Bearing(At<Vec3>(second_));
    const float first = Apart(bearing_, to_first);
    return Apart(bearing_, to_second) >= first;
  }
  float AcrossToTheSecond() const { return std::fabs(target_.z - At<Vec3>(second_).z); }
  float AcrossToTheFirst() const { return std::fabs(target_.z - At<Vec3>(first_).z); }

 private:
  uint64_t Team() { return Call<uint64_t>(s_, pes_fn_140A48A30, Main(), side_); }
  float Apart(float from, float to) { return std::fabs(Call<float>(s_, pes_fn_14043A0A0, from, to)); }
  float Bearing(const Vec3& to) {
    if (to.z == z_ && to.x == x_) return 0;
    float radians = Call<float>(s_, pes_fn_140A92D40, to.x - x_, to.z - z_);
    if (0 > radians) radians += kTwoPi;
    return radians * kDegreesPerRadian;
  }

  PesState& s_;
  const uint64_t ai_;
  const uint32_t man_, side_;
  const uint64_t first_, second_;
  const uint64_t team_;
  Vec3 target_{};
  float heading_ = 0, line_ = 0, x_ = 0, z_ = 0, bearing_ = 0;
  uint8_t way_ = 0;
};

// (what the computer's team knows, a man, the first place, the second)
void DoesHisRunLeanToTheFirst(PesState& s) {
  const uint64_t ai = s.gpr[RCX], first = s.gpr[R8], second = s.gpr[R9], entry = s.gpr[RSP];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] = entry - kFrame;
  Him he(s, ai, man, first, second);
  const bool leans = pes::run_side::LeansToTheFirst(he, {});
  s.gpr[RSP] = entry, s.gpr[RAX] = leans;
}

}  // namespace

PES_REPLACE_ANSWERS(140595260, DoesHisRunLeanToTheFirst, 1)
