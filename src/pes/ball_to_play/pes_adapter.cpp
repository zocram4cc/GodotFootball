// Between PES's match and to_play.hpp.
#include <cmath>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../pes_call.hpp"
#include "../carrier_memory.hpp"
#include "to_play.hpp"

#define PES_FUNCTIONS(X) \
  X(140A63020) X(140A48910) X(140A48A10) X(140A57800) X(140A57720) X(14046F230) X(14043A0A0) X(141E532D0) X(140A6C6D0) X(14042D470) X(140A3E190)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::ball_to_play::kStock;
using pes::carrier::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };

constexpr uint64_t kTeamsAnalysis = 0x18, kTeamsBallEvents = 0xE0;
constexpr uint64_t kAnalysisDepth = 0x247BE, kAnalysisRankDistance = 0x24710, kAnalysisStick = 0x247D4;
constexpr uint64_t kMatchTick = 0x1198;
constexpr uint64_t kFrame = 0x58, kScratchVelocity = 0x20, kScratchHeading = 0x70;

class PesMatch final : public pes::ball_to_play::Match {
 public:
  PesMatch(PesState& s, uint64_t teams) : s_(s), teams_(teams), side_(s.gpr[RDX]), analysis_(At<uint64_t>(teams + kTeamsAnalysis)) {}

  uint32_t Passer() override { return Ask<uint32_t>(pes_fn_140A63020, teams_, side_); }
  uint8_t Doing(uint32_t man) override { return At<uint8_t>(Ask<uint64_t>(pes_fn_140A48910, Main(), man) + 1); }
  float SquaredToBall(uint32_t man) override {
    const uint32_t index = At<uint8_t>(analysis_ + kAnalysisDepth + man) + (man >= 11 ? 11 : 0);
    return At<float>(analysis_ + kAnalysisRankDistance + index * 8);
  }
  float BallHeight() override { return At<float>(Ask<uint64_t>(pes_fn_140A57800, Ball()) + 4); }
  float DirectionOffBall(uint32_t man) override {
    motion_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), man);
    const uint64_t velocity = Ask<uint64_t>(pes_fn_140A57720, Ball());
    const uint64_t heading = Ask<uint64_t>(pes_fn_14046F230, velocity, Scratch(kScratchHeading));
    return std::fabs(Ask<float>(pes_fn_14043A0A0, At<float>(analysis_ + kAnalysisStick + man * 4), At<float>(heading)));
  }
  float BallKmh() override {
    const Vec3& v = At<Vec3>(Ask<uint64_t>(pes_fn_140A57720, Ball()));
    return std::sqrt(v.z * v.z + v.x * v.x) * 3.5999999046325684f;
  }
  float HisKmh(uint32_t) override {
    const float slowest = 0.6944444179534912f / TicksPerSecond();
    const Vec3& v = At<Vec3>(Ask<uint64_t>(pes_fn_140A6C6D0, motion_, Scratch(kScratchVelocity), slowest));
    return Ask<float>(pes_fn_14042D470, std::sqrt(v.z * v.z + v.x * v.x));
  }
  pes::ball_to_play::BallEvent LastEvent() override {
    const uint64_t e = Ask<uint64_t>(pes_fn_140A3E190, At<uint64_t>(teams_ + kTeamsBallEvents), 0);
    return {At<int32_t>(e), At<int32_t>(e + 0x10), At<int32_t>(e + 0x38)};
  }
  uint32_t Tick() override { return At<uint32_t>(At<uint64_t>(Main() + pes::carrier::kMainMatch) + kMatchTick); }
  float TicksPerSecond() override { return Ask<float>(pes_fn_141E532D0); }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  static uint64_t Main() { return At<uint64_t>(pes::carrier::kMatchMain); }
  static uint64_t Ball() { return At<uint64_t>(Main() + pes::carrier::kMainBall); }
  uint64_t Scratch(uint64_t offset) const { return s_.gpr[RSP] + offset; }

  PesState& s_;
  uint64_t teams_, side_, analysis_, motion_ = 0;
};

// (teams) -> al
void HasTheBallToPlay(PesState& s) {
  const uint64_t teams = s.gpr[RCX];
  s.gpr[RSP] -= kFrame;
  PesMatch match(s, teams);
  const bool answer = pes::ball_to_play::HasTheBallToPlay(match, kStock);
  s.gpr[RSP] += kFrame;
  s.gpr[RAX] = answer;
}

}  // namespace

PES_REPLACE_ANSWERS(1405A5C90, HasTheBallToPlay, 1)
