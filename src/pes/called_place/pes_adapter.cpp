// Between PES's match and called_place.hpp (0x140595CB0).
#include <cmath>
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "called_place.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A48A10) X(141E532D0) X(140A92D40) X(14043A0A0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x68, kAiAnalysis = 0x18, kAnalysisBall = 0x2482C, kTeamHeading = 0x250;
constexpr uint64_t kTeamWordOfTheMan = 0xA2A0, kTeamCall = 0x290, kTeamCallSide = 0x2A4, kTeamCallStride = 64;
constexpr uint64_t kFieldBoxHalfWidth = 0x1C;
constexpr float kDegreesPerRadian = 57.2957763671875f, kTwoPi = 6.2831854820251465f;

class Him {
 public:
  Him(PesState& s, uint64_t ai, uint32_t man, uint64_t place)
      : s_(s), ai_(ai), man_(man), side_(uint32_t(SideOf(man))), nth_(man <= 21 ? man % kTeamSize : 0), place_(At<Vec3>(place)) {}

  int HisCall(int word) {
    if (At<int32_t>(Team() + kTeamWordOfTheMan + 4 * nth_) != word) return 0;
    return At<int32_t>(Team() + nth_ * kTeamCallStride + kTeamCall);
  }
  float PlaceAcross() const { return place_.z; }
  float GoalAreaHalfWidth() const { return FieldAt(kFieldGoalAreaHalfWidth); }
  float BoxHalfWidth() const { return FieldAt(kFieldBoxHalfWidth); }
  float BallAcross() const { return At<Vec3>(At<uint64_t>(ai_ + kAiAnalysis) + kAnalysisBall).z; }
  void LooksAhead(float seconds) {
    const uint32_t ticks = uint32_t(int64_t(Call<float>(s_, pes_fn_141E532D0) * seconds + 0.5f));
    const uint64_t motion = Call<uint64_t>(s_, pes_fn_140A48A10, Main(), man_);
    const float t = float(ticks);
    const Vec3 &at = At<Vec3>(motion + kMotionPosition), &v = At<Vec3>(motion + kMotionVelocity);
    x_ = t * v.x + at.x, z_ = t * v.z + at.z;
  }
  float DegreesFromTheAttack() {
    const float heading = At<float>(Team() + kTeamHeading);
    float bearing = 0;
    if (place_.z != z_ || place_.x != x_) {
      bearing = Call<float>(s_, pes_fn_140A92D40, place_.x - x_, place_.z - z_);
      if (0 > bearing) bearing += kTwoPi;
      bearing *= kDegreesPerRadian;
    }
    return std::fabs(Call<float>(s_, pes_fn_14043A0A0, heading, bearing));
  }
  float CalledSide() { return At<float>(Team() + nth_ * kTeamCallStride + kTeamCallSide); }
  float AcrossThen() const { return z_; }

 private:
  uint64_t Team() { return Call<uint64_t>(s_, pes_fn_140A48A30, Main(), side_); }

  PesState& s_;
  const uint64_t ai_;
  const uint32_t man_, side_, nth_;
  const Vec3& place_;
  float x_ = 0, z_ = 0;
};

// (what the computer's team knows, a man, the place)
void MayHeBeSentThere(PesState& s) {
  const uint64_t ai = s.gpr[RCX], place = s.gpr[R8], entry = s.gpr[RSP];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] = entry - kFrame;
  Him he(s, ai, man, place);
  const bool may = pes::called_place::MayBeSentThere(he, {});
  s.gpr[RSP] = entry, s.gpr[RAX] = may;
}

}  // namespace

PES_REPLACE_ANSWERS(140595CB0, MayHeBeSentThere, 1)
