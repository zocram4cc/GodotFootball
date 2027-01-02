// Between PES's match and run_for_carrier.hpp (0x140675DE0).
#include <cmath>
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "run_for_carrier.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A48A10) X(14043A0A0) X(1415A1780) X(140A4FEA0) X(1405969B0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x78, kSixth = 0x30, kAiAnalysis = 0x18, kAnalysisBall = 0x2482C, kTeamHeading = 0x250;
constexpr uint64_t kTeamCalled = 0xB8E8, kTeamCalledMan = 0xB8D8, kTeamCalledBy = 0xB8D4, kTeamCalledZ = 0xB8E4;  // INF

struct Asked {  // PES's record of the run
  uint32_t side;
  float first_bearing, second_bearing, unknown_0C, first_squared, second_squared;
};

class Him {
 public:
  Him(PesState& s, uint64_t ai, uint32_t man, const Vec3& place, const Asked& asked, uint8_t made)
      : s_(s), ai_(ai), man_(man), place_(place), asked_(asked), made_(made) {}

  int Made() const { return made_; }
  bool IsCalledToAbout(float metres) {
    if (!At<uint8_t>(Team() + kTeamCalled)) return false;
    if (man_ != At<uint32_t>(Team() + kTeamCalledMan)) return false;
    if (At<uint32_t>(Team() + kTeamCalledBy) >= kPlayers) return false;
    return metres > std::fabs(place_.z - At<float>(Team() + kTeamCalledZ));
  }
  float FirstSquared() const { return asked_.first_squared; }
  float SecondSquared() const { return asked_.second_squared; }
  void LooksAtTheAttack() { heading_ = At<float>(Team() + kTeamHeading); }
  float FirstDegreesOffTheAttack() { return Apart(heading_, asked_.first_bearing); }
  float SecondDegreesOffTheAttack() { return Apart(asked_.second_bearing, heading_); }  // PES asks this one the other way round
  bool IsAnOpponentOnTheWay(float angle, float more) {
    const uint64_t analysis = At<uint64_t>(ai_ + kAiAnalysis);
    const float length = Call<float>(s_, pes_fn_1415A1780, asked_.second_squared) + more;
    const uint32_t other = asked_.side <= 1 ? uint32_t(asked_.side == 0) : 0;
    return Call<bool>(s_, pes_fn_140A4FEA0, ai_, other, analysis + kAnalysisBall, asked_.second_bearing, angle, length, 0.f, uint8_t{1});
  }
  bool FindsTheCarrier() {
    carrier_ = Call<uint32_t>(s_, pes_fn_1405969B0, ai_, asked_.side);
    return carrier_ < kPlayers;
  }
  float DegreesTheCarrierIsTurnedAway() {
    const uint64_t motion = Call<uint64_t>(s_, pes_fn_140A48A10, Main(), carrier_);
    return Apart(At<float>(motion + kMotionFacing), asked_.second_bearing);
  }

 private:
  uint64_t Team() { return Call<uint64_t>(s_, pes_fn_140A48A30, Main(), asked_.side); }
  float Apart(float from, float to) { return std::fabs(Call<float>(s_, pes_fn_14043A0A0, from, to)); }

  PesState& s_;
  const uint64_t ai_;
  const uint32_t man_;
  const Vec3& place_;
  const Asked& asked_;
  const uint8_t made_;
  float heading_ = 0;
  uint32_t carrier_ = kNobody;
};

// (what the computer's team knows, a man, the place, the run's record, -, a count)
void MayHeRunOnTheCarrier(PesState& s) {
  const uint64_t ai = s.gpr[RCX], place = s.gpr[R8], asked = s.gpr[R9], entry = s.gpr[RSP];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  const uint8_t made = At<uint8_t>(entry + kSixth);
  s.gpr[RSP] = entry - kFrame;
  Him he(s, ai, man, At<Vec3>(place), At<Asked>(asked), made);
  const bool may = pes::run_for_carrier::MayRun(he, {});
  s.gpr[RSP] = entry, s.gpr[RAX] = may;
}

}  // namespace

PES_REPLACE_ANSWERS(140675DE0, MayHeRunOnTheCarrier, 1)
