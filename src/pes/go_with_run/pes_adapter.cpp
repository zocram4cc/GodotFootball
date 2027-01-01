// Between PES's match and go_with.hpp: should a man go with a run (0x14052E310).
#include <bit>
#include <cstdint>
#include <cmath>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "go_with.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A4DB20) X(141E5D4C0) X(140A48A10) X(141E532D0) X(140A6C6D0) X(140A489F0) X(140A58320) X(140A92D40) X(140526430) X(1408C50A0) X(14052C440) X(140458740) X(140481B00) X(1405A4830)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x148;  // PES's stack below its caller's: what it calls runs there
// Where on it PES keeps what it lends out.
constexpr uint64_t kFifth = 0x20, kAhead = 0x34, kVector = 0x38, kRunnerPlace = 0x60;
constexpr uint64_t kAskSide = 0x10, kAskSkills = 0x08, kPlanCache = 0x1B50, kTeamDirection = 0x254, kTeamHas = 0x558, kTeamRecords = 0x8E08;
constexpr uint64_t kAnalysisSideLine = 0x44, kAnalysisEachSide = 0x14, kMatchFlags = 0x1748;
constexpr uint64_t kMotionAt = 0x55C, kMotionAction = 0x5D0, kFieldBoxLine = 0x18, kFieldBoxHalfWidth = 0x1C;
constexpr float kStill_m_per_s = 0.6944444179534912f;

class Run {
 public:
  Run(PesState& s, uint64_t entry)
      : s_(s), stack_(entry - kFrame), plan_(s.gpr[RCX]), ask_(s.gpr[RDX]), him_(uint32_t(s.gpr[R8])), other_(uint32_t(s.gpr[R9])),
        runner_(At<uint32_t>(entry + 0x28)), side_(At<int32_t>(ask_ + kAskSide)), teams_(At<uint64_t>(ask_)) {}

  float RunnerSpeed() {
    direction_ = At<uint8_t>(Team() + kTeamDirection);
    Ask(pes_fn_140A4DB20, stack_ + kAhead, uint32_t(direction_));
    Ask(pes_fn_141E5D4C0, At<uint64_t>(ask_ + kAskSkills), 188);  // PES asks and does not use it
    runner_motion_ = Motion(runner_);
    return Length(Velocity(runner_motion_));
  }
  float TicksASecond() { return Ask<float>(pes_fn_141E532D0); }
  void LookAtTheOthers() {
    runner_card_ = Ask<uint64_t>(pes_fn_140A489F0, Main(), runner_);
    other_motion_ = Motion(other_);
    other_card_ = Ask<uint64_t>(pes_fn_140A489F0, Main(), other_);
    field_ = At<uint64_t>(Main() + kMainField);
    team_ = Team();
  }
  int RunnerClass() { return Ask<int>(pes_fn_140A58320, runner_card_); }
  int OtherClass() { return Ask<int>(pes_fn_140A58320, other_card_); }
  float RunnerOffAhead() {
    const Vec3 v = At<Vec3>(Velocity(runner_motion_));
    float heading = 0;
    if (v.z != 0 || v.x != 0) {
      heading = Ask<float>(pes_fn_140A92D40, v.x, v.z);
      if (0 > heading) heading += 6.2831854820251465f;
      heading = InACircle(heading * 57.2957763671875f);
    }
    return OffAheadOf(heading);
  }
  float OtherSpeed() { return Length(Velocity(other_motion_)); }
  float Sign() const { return float(int8_t(direction_)); }
  float BoxLine() const { return At<float>(field_ + kFieldBoxLine); }
  float BoxHalfWidth() const { return At<float>(field_ + kFieldBoxHalfWidth); }
  float OtherUp() const { return At<float>(other_motion_ + kMotionAt); }
  float OtherAcross() const { return At<float>(other_motion_ + kMotionAt + 8); }
  int WhoOfOursHasTheRunner() {
    const uint64_t match = At<uint64_t>(Main() + kMainMatch);
    for (int slot = 0; slot < kTeamSize; ++slot) {
      const int man = side_ * kTeamSize + slot;
      if (uint32_t(man) > uint32_t(kPlayers - 1) || !At<uint8_t>(match + kMatchFlags + man)) continue;
      if (At<uint32_t>(team_ + kTeamHas + 4 * slot) != runner_) continue;
      his_ = uint32_t(man) == him_;
      return his_ ? -1 : man;
    }
    return -1;
  }
  bool IsTheRunnerHis() const { return his_; }
  void KeepTheRunnersPlace() { At<Vec3>(stack_ + kRunnerPlace) = At<Vec3>(runner_motion_ + kMotionAt); }
  float CachedValueOf(int holder) {
    const uint32_t nth_holder = uint32_t(holder) % kTeamSize, nth_runner = runner_ <= uint32_t(kPlayers - 1) ? runner_ % kTeamSize : 0;
    float& cached = At<float>(plan_ + kPlanCache + 4 * (uint64_t(nth_holder) * kTeamSize + nth_runner));
    if (cached == -1.0f) {
      const uint64_t motion = Motion(uint32_t(holder));
      At<Vec3>(stack_ + kVector) = At<Vec3>(motion + kMotionAt);
      cached = Ask<float>(pes_fn_140526430, ask_, stack_ + kVector, stack_ + kRunnerPlace, uint32_t(direction_), 0);
    }
    return cached;
  }
  void TouchHisRecord() {
    Ask(pes_fn_1408C50A0, team_ + kTeamRecords, him_ <= uint32_t(kPlayers - 1) ? him_ % kTeamSize : 0u, 3);
    his_motion_ = Motion(him_);
  }
  float RunnerUp() const { return At<float>(stack_ + kRunnerPlace); }
  float HisUp() {
    At<Vec3>(stack_ + kVector) = At<Vec3>(his_motion_ + kMotionAt);
    return At<float>(stack_ + kVector);
  }
  bool TestOfTheOther() { return Ask<bool>(pes_fn_14052C440, ask_, other_); }
  float SidesLine() const {
    const uint64_t analysis = At<uint64_t>(teams_ + 0x18);
    return At<float>(analysis + kAnalysisSideLine + int64_t(side_) * int64_t(kAnalysisEachSide));
  }
  float OtherOffAheadByPes() { return Ask<float>(pes_fn_140481B00, stack_ + kAhead, OtherHeading()); }
  float OtherOffAhead() { return OffAheadOf(InACircle(OtherHeading())); }
  int RunnerAction() const { return At<int32_t>(runner_motion_ + kMotionAction); }
  int OtherAction() const { return At<int32_t>(other_motion_ + kMotionAction); }
  bool PassesTheRunnerTest() { return Ask<bool>(pes_fn_1405A4830, teams_, runner_, 0, 1); }  // of the teams
  float RunnerToOtherSquared() const {
    const float x = At<float>(runner_motion_ + kMotionAt) - OtherUp();
    const float z = At<float>(runner_motion_ + kMotionAt + 8) - OtherAcross();
    return z * z + x * x;
  }

 private:
  uint64_t Team() { return Ask<uint64_t>(pes_fn_140A48A30, Main(), side_); }
  uint64_t Motion(uint32_t man) { return Ask<uint64_t>(pes_fn_140A48A10, Main(), man); }
  float StillPerTick() { return kStill_m_per_s / Ask<float>(pes_fn_141E532D0); }
  uint64_t Velocity(uint64_t motion) {
    const float still = StillPerTick();
    return Ask<uint64_t>(pes_fn_140A6C6D0, motion, stack_ + kVector, still);
  }
  static float Length(uint64_t at) {
    const Vec3& v = At<Vec3>(at);
    return std::sqrt(v.y * v.y + v.x * v.x + v.z * v.z);
  }
  float OtherHeading() {
    const float still = StillPerTick();
    return Ask<float>(pes_fn_140458740, other_motion_, still);
  }
  static float InACircle(float degrees) {
    if (0 > degrees) return degrees + 360.0f;
    return degrees < 360.0f ? degrees : degrees - 360.0f;
  }
  float OffAheadOf(float heading) const {
    const float off = heading - At<float>(stack_ + kAhead);
    if (!(std::fabs(off) > 180.0f)) return off;
    return off - (0 <= off ? 1.0f : -1.0f) * 360.0f;
  }
  template <typename Result = void, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }

  PesState& s_;
  const uint64_t stack_, plan_, ask_;
  const uint32_t him_, other_, runner_;
  const int32_t side_;
  const uint64_t teams_;
  uint64_t runner_motion_ = 0, runner_card_ = 0, other_motion_ = 0, other_card_ = 0, his_motion_ = 0, field_ = 0, team_ = 0;
  uint8_t direction_ = 0;
  bool his_ = false;
};

// (the plan, what is asked, the man, the other, the runner) -> whether
void GoWith(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Run run(s, entry);
  s.gpr[RSP] = entry - kFrame;
  const bool go = pes::go_with_run::IsOneToGoWith(run);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = go;
}

}  // namespace

PES_REPLACE_ANSWERS(14052E310, GoWith, 1, {s.gpr[1] + kPlanCache, 4 * 11 * 11})
