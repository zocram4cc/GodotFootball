// The keeper's hands where PES asks: (what the caller hands over, the keeper, the frames ahead, unused, out: ticks to wait) -> what he does.
#include <cmath>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "hands.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140A57650) X(141E532D0) X(140A489F0) X(14124DAD0) X(140A3E190) X(140A6CBD0) X(140A48A10) X(141E5CA20) X(140A57450) X(14046F230)      \
  X(140A6CF70) X(14043A0A0) X(140A6C990) X(140A48910) X(140A6E450) X(140439EF0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::Call;
using pes::Vec3;
using pes::shape::AddressOf;
using pes::shape::Main;
using namespace pes::keeper_hands;

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8 };

constexpr uint64_t kMainMatch = 0x270, kMainBall = 0x40, kMatchClock = 0x1198, kGlobalOfSettings = 0x1437F4808;
constexpr uint64_t kAnalysis = 0x18, kEvents = 0xE0, kAnalysisBearings = 0x247D4, kEventSide = 0x04, kEventFrame = 0x10, kEventSpot = 0x50;
constexpr uint64_t kBodyPlace = 0x55C, kBodyFacing = 0x554, kBodyVelocity = 0x574, kAbilityCatching = 0x22, kAbilityReach = 0x31, kSettingSeconds = 0x20;
constexpr float kVelocity = 0.6944444444444444f;

class PesMatch : public Match {
 public:
  PesMatch(PesState& s, uint64_t caller, uint32_t player, const Numbers& n)
      : s_(s), caller_(caller), player_(player), n_(n), ball_(At<uint64_t>(Main() + kMainBall)) {}

  float BallKmh(int frame) override {
    const float a_tick = Call<float>(s_, pes_fn_140A57650, ball_, frame);
    return FpsAsked() * 60.0f * 60.0f / 1000.0f * a_tick;
  }
  float CatchingAbility() override { return float(At<uint8_t>(Gifts() + kAbilityCatching)); }
  float ReachAbility() override { return float(At<uint8_t>(Gifts() + kAbilityReach)); }
  Vec3 SpotOfTheEvent() override {
    Vec3 out{};
    Call(s_, pes_fn_140A6CBD0, Event() + kEventSpot, AddressOf(out));
    return out;
  }
  Vec3 Place() override { return At<Vec3>(Body() + kBodyPlace); }
  void AskSetting() override { setting_ = Call<uint64_t>(s_, pes_fn_141E5CA20, At<uint64_t>(kGlobalOfSettings), n_.setting); }
  float Setting() override { return At<float>(setting_ + kSettingSeconds); }
  int SinceEvent() override {
    event_ = Event();
    return int(At<uint32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchClock) - At<uint32_t>(event_ + kEventFrame));
  }
  int EventSide() override { return At<int32_t>(event_ + kEventSide); }
  float BallCourse(int frame) override {
    float velocity[4] = {}, out[4] = {};
    const uint64_t going = Call<uint64_t>(s_, pes_fn_140A57450, ball_, AddressOf(velocity), frame);
    return At<float>(Call<uint64_t>(s_, pes_fn_14046F230, going, AddressOf(out)));
  }
  float BearingOfTheAnalysis() override { return At<float>(At<uint64_t>(caller_ + kAnalysis) + kAnalysisBearings + 4 * int64_t(int32_t(player_))); }
  float Facing() override { return At<float>(Body() + kBodyFacing); }
  Vec3 BallAt(int frame) override {
    ball_at_ = Call<uint64_t>(s_, pes_fn_140A6CF70, ball_, frame);
    return At<Vec3>(ball_at_);
  }
  float Turn(float from, float to) override { return Call<float>(s_, pes_fn_14043A0A0, from, to); }
  float KmhNow() override {
    const uint64_t body = Body();
    const float per = kVelocity / FpsAsked();
    Vec3 out{};
    Call(s_, pes_fn_140A6C990, body, AddressOf(out), per);
    const float scale = FpsAsked() * 60.0f * 60.0f / 1000.0f;
    return scale * std::sqrt(out.y * out.y + out.x * out.x + out.z * out.z);
  }
  bool MotionForbids() override {
    const uint64_t motion = Call<uint64_t>(s_, pes_fn_140A48910, Main(), player_);
    return Call<bool>(s_, pes_fn_140A6E450, int(At<int8_t>(motion + 1)));
  }
  float Course() override {
    float out[4] = {};
    return At<float>(Call<uint64_t>(s_, pes_fn_14046F230, Body() + kBodyVelocity, AddressOf(out)));
  }
  float BearingToTheBall(const Vec3&) override { return Call<float>(s_, pes_fn_140439EF0, Body() + kBodyPlace, ball_at_); }
  float Fps() override { return FpsAsked(); }

 private:
  float FpsAsked() { return Call<float>(s_, pes_fn_141E532D0); }
  uint64_t Body() { return Call<uint64_t>(s_, pes_fn_140A48A10, Main(), player_); }
  uint64_t Gifts() { return Call<uint64_t>(s_, pes_fn_14124DAD0, Call<uint64_t>(s_, pes_fn_140A489F0, Main(), player_)); }
  uint64_t Event() { return Call<uint64_t>(s_, pes_fn_140A3E190, At<uint64_t>(caller_ + kEvents), 0); }

  PesState& s_;
  const uint64_t caller_;
  const uint32_t player_;
  const Numbers& n_;
  const uint64_t ball_;
  uint64_t setting_ = 0, event_ = 0, ball_at_ = 0;
};

void KeeperHands(PesState& s) {
  const uint64_t caller = s.gpr[RCX], wait_at = At<uint64_t>(s.gpr[4] + 0x28);
  const uint32_t player = uint32_t(s.gpr[RDX]);
  const int frame = int32_t(uint32_t(s.gpr[R8])), side = int32_t(player) >= 11 && int32_t(player) < 22;
  const Numbers numbers{};
  const pes::StackRoom room(s, 0x128);
  PesMatch m(s, caller, player, numbers);
  int wait = 0;
  s.gpr[RAX] = uint32_t(Choose(m, side, frame, wait, numbers));
  At<int32_t>(wait_at) = wait;
}

}  // namespace

PES_REPLACE_ANSWERS(140586A10, KeeperHands, 4, {At<uint64_t>(s.gpr[4] + 0x28), 4}, {s.gpr[4] + 0x28, 8, true})  // PES uses its fifth argument's place up
