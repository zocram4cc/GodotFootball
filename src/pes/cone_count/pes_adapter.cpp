// Between PES's match and count.hpp.
#include <bit>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../pes_call.hpp"
#include "count.hpp"

#define PES_FUNCTIONS(X) X(140A48A10) X(140A48A30) X(140456EA0) X(140A92D40) X(140A4C4E0) X(140481B00)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::cone_count::Motion;
using pes::cone_count::Vec3;

enum { RAX = 0, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kTeamPlan = 0xC48, kPlanMarked = 0x3F8C;
constexpr uint64_t kMotionPosition = 0x55C, kMotionVelocity = 0x574;
constexpr uint64_t kFrame = 0xF8, kSideSlot = 0x108;  // PES keeps the side in the second argument's home slot and hands its address on

class PesMatch final : public pes::cone_count::Match {
 public:
  PesMatch(PesState& s, uint32_t man, uint64_t heading, uint64_t half_angle)
      : s_(s), side_(man >= 11 && man < 0x80000000 ? 1 : 0), heading_(heading), half_angle_(half_angle), side_at_(s.gpr[RSP] + kSideSlot) {
    s.wr(side_at_, side_, 4);
  }

  Motion MotionOf(uint32_t man) override {
    const uint64_t motion = Ask<uint64_t>(pes_fn_140A48A10, Main(), man);
    if (motion == 0) return {nullptr, nullptr};
    return {&At<Vec3>(motion + kMotionPosition), &At<Vec3>(motion + kMotionVelocity)};
  }
  uint32_t OtherSide() override { return Ask<uint32_t>(pes_fn_140456EA0, side_at_); }
  bool Marked3F8C(uint32_t number) override {
    return At<int32_t>(Ask<uint64_t>(pes_fn_140A48A30, Main(), side_) + kTeamPlan + kPlanMarked + number * 4) != 0;
  }
  float Atan2(float x, float z) override { return Ask<float>(pes_fn_140A92D40, x, z); }
  float HalfAngleFor(float widening) override { return At<float>(Ask<uint64_t>(pes_fn_140A4C4E0, half_angle_, side_at_, widening)); }
  float OffHeading(float bearing) override { return Ask<float>(pes_fn_140481B00, heading_, bearing); }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  static uint64_t Main() { return At<uint64_t>(pes::carrier::kMatchMain); }

  PesState& s_;
  int side_;
  uint64_t heading_, half_angle_, side_at_;
};

// (unused, man, heading, half angle, length, ticks ahead, everyone, nearest) -> how many
void CountInCone(PesState& s) {
  const uint32_t man = uint32_t(s.gpr[RDX]);
  const uint64_t heading = s.gpr[R8], half_angle = s.gpr[R9], entry = s.gpr[RSP];
  const pes::cone_count::Cone cone{At<float>(entry + 0x28), At<float>(entry + 0x40), At<uint8_t>(entry + 0x30), At<uint8_t>(entry + 0x38) != 0};
  uint8_t count = 0;
  if (man < pes::cone_count::kPlayers) {
    s.gpr[RSP] -= kFrame;
    PesMatch match(s, man, heading, half_angle);
    count = pes::cone_count::CountInCone(match, pes::cone_count::kStock, man, cone);
    s.gpr[RSP] += kFrame;
  }
  s.gpr[RAX] = count;
}

}  // namespace

PES_REPLACE_ANSWERS(140A4E3F0, CountInCone, 1)
