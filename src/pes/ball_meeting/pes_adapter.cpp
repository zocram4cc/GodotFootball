// Between PES's match and meeting.hpp.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../pes_call.hpp"
#include "meeting.hpp"

#define PES_FUNCTIONS(X)                                                                                                            \
  X(140A6CF70) X(140A48A10) X(140A48A30) X(140A489F0) X(140A57650) X(141E532D0) X(141E532E0) X(140477130) X(14042D470) X(1404C8DC0) \
  X(140A92D40) X(14043A0A0) X(140A3E190) X(1406B4580)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::ball_meeting::Found;
using pes::ball_meeting::kStock;
using pes::ball_meeting::Touch;
using pes::ball_meeting::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kTeamsAnalysis = 0x18, kTeamsBallEvents = 0xE0, kAnalysisSides = 0x24840, kSideBytes = 88;
constexpr uint64_t kAnalysisDepth = 0x247BE, kAnalysisRankDistance = 0x24710, kTeamValue6A4 = 0x6A4;
constexpr uint64_t kMotionPosition = 0x55C, kMotionVelocity = 0x574;
constexpr uint64_t kFrame = 0x128;
// What PES is handed about the man: who (+4), the thought's match (+0x38) and what 0x1406B4580 asks (+0x40).
constexpr uint64_t kWhoMan = 0x04, kWhoTeams = 0x38, kWhoAsks = 0x40;

class PesMatch final : public pes::ball_meeting::Match {
 public:
  PesMatch(PesState& s, uint64_t who, uint32_t man)
      : s_(s), who_(who), teams_(At<uint64_t>(who + kWhoTeams)), ball_(At<uint64_t>(Main() + pes::carrier::kMainBall)), man_(man) {}

  const Vec3& BallAt(uint32_t tick) override {
    const uint64_t at = Ask<uint64_t>(pes_fn_140A6CF70, ball_, tick);
    if (first_ball == 0) first_ball = at;
    return At<Vec3>(at);
  }
  float BallSpeedAt(uint32_t tick) override { return Ask<float>(pes_fn_140A57650, ball_, tick); }
  float TicksPerSecond() override { return Ask<float>(pes_fn_141E532D0); }
  uint32_t SecondOfTicks() override { return Ask<uint32_t>(pes_fn_141E532E0); }
  const Vec3& Place(uint32_t) override { return At<Vec3>(motion_ + kMotionPosition); }
  // PES reads his motion once, after the ball's place, and keeps it.
  const Vec3& Velocity(uint32_t) override {
    if (motion_ == 0) motion_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), man_);
    return At<Vec3>(motion_ + kMotionVelocity);
  }
  float Kmh() override { return Ask<float>(pes_fn_140477130, motion_); }
  float ToKmh(float metres_a_tick) override { return Ask<float>(pes_fn_14042D470, metres_a_tick); }
  float Line4C8DC0(float value) override { return Ask<float>(pes_fn_1404C8DC0, value); }
  int TeamValue6A4(int side, uint32_t number) override {
    return team_value = At<int32_t>(Ask<uint64_t>(pes_fn_140A48A30, Main(), side) + kTeamValue6A4 + number * 4);
  }
  float OtherSideReach(int side) override { return At<float>(OtherSide(side) + 4); }
  int32_t OtherSideMan(int side) override { return At<int32_t>(OtherSide(side)); }
  float RankedSquared(int32_t man) override {
    const uint64_t analysis = Analysis();
    const uint32_t index = At<uint8_t>(analysis + int64_t(man) + kAnalysisDepth) + (man >= 11 ? 11 : 0);
    return At<float>(analysis + kAnalysisRankDistance + index * 8);
  }
  float FieldHalfLength() override { return At<float>(Field() + 0x00); }
  float GoalHalfWidth() override { return At<float>(Field() + 0x08); }
  float Atan2(float x, float z) override { return Ask<float>(pes_fn_140A92D40, x, z); }
  float AngleBetween(float a, float b) override { return Ask<float>(pes_fn_14043A0A0, a, b); }
  int LastEventNote() override { return At<int32_t>(Ask<uint64_t>(pes_fn_140A3E190, At<uint64_t>(teams_ + kTeamsBallEvents), 0) + 0x1C); }
  bool Restricted1398(uint32_t man) override { return At<uint8_t>(Ask<uint64_t>(pes_fn_140A489F0, Main(), man) + 0x1398) != 0; }
  bool Find(Touch& touch, Found& found) override {
    return Ask<bool>(pes_fn_1406B4580, At<uint64_t>(who_ + kWhoAsks), 56, ball_, reinterpret_cast<uint64_t>(&touch), reinterpret_cast<uint64_t>(&found));
  }

  uint64_t first_ball = 0;
  int32_t team_value = 0;

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  static uint64_t Main() { return At<uint64_t>(pes::carrier::kMatchMain); }
  static uint64_t Field() { return At<uint64_t>(Main() + pes::carrier::kMainField); }
  uint64_t Analysis() const { return At<uint64_t>(teams_ + kTeamsAnalysis); }
  uint64_t OtherSide(int side) const {
    const int other = side < 2 ? side ^ 1 : 0;
    return Analysis() + kAnalysisSides + (other < 2 ? other * kSideBytes : 0);
  }

  PesState& s_;
  uint64_t who_, teams_, ball_, motion_ = 0;
  uint32_t man_;
};

// (touched, now, forced now, found, record, at tick, after, later, way, tick, start tick, who, how, no target, target, facing, flags) -> al
void MeetsTheBall(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  const auto argument = [&](int nth) { return s.rd(entry + 0x28 + (nth - 5) * 8, 8); };
  const uint64_t touched = s.gpr[RCX], now = s.gpr[RDX], forced_now = s.gpr[R8], found_at = s.gpr[R9], touch_at = argument(5);
  const uint64_t at_tick = argument(6), after = argument(7), later = argument(8), way = argument(9);
  const uint32_t tick = At<uint32_t>(argument(10)), start = uint32_t(argument(11));
  const uint64_t who = argument(12), how = argument(13);
  const uint8_t no_target = uint8_t(argument(14)), flags = uint8_t(argument(17));
  const uint64_t target = argument(15), facing = argument(16);

  s.gpr[RSP] -= kFrame;
  const uint32_t man = At<uint32_t>(who + kWhoMan);
  PesMatch match(s, who, man);
  const pes::ball_meeting::Asked asked{man, tick, start, At<Vec3>(target), At<float>(facing), At<uint8_t>(how), no_target, flags};
  const pes::ball_meeting::Answer out{At<uint8_t>(touched),  At<uint8_t>(now),    At<uint8_t>(forced_now), At<int32_t>(at_tick),
                                      At<int32_t>(after),    At<uint8_t>(later),  &At<uint16_t>(way)};
  const bool met = pes::ball_meeting::MeetsTheBall(match, kStock, asked, At<Touch>(touch_at), At<Found>(found_at), out);
  // PES uses three of its caller's argument slots, once read, for its own: the pitch, the first ball place and the team's value.
  At<uint64_t>(entry + 0x28) = At<uint64_t>(At<uint64_t>(pes::carrier::kMatchMain) + pes::carrier::kMainField);
  At<uint64_t>(entry + 0x50) = match.first_ball;
  At<int32_t>(entry + 0x58) = match.team_value;
  s.gpr[RSP] += kFrame;
  s.gpr[RAX] = met;
}

}  // namespace

PES_REPLACE_ANSWERS(140581D40, MeetsTheBall, 1, {s.gpr[RCX], 1}, {s.gpr[RDX], 1}, {s.gpr[R8], 1}, {s.gpr[R9], sizeof(Found)},
                    {s.rd(s.gpr[RSP] + 0x28, 8), sizeof(Touch)}, {s.rd(s.gpr[RSP] + 0x30, 8), 4}, {s.rd(s.gpr[RSP] + 0x38, 8), 4},
                    {s.rd(s.gpr[RSP] + 0x40, 8), 1}, {s.rd(s.gpr[RSP] + 0x48, 8), 6},
                    {s.gpr[RSP] + 0x28, 8}, {s.gpr[RSP] + 0x50, 8}, {s.gpr[RSP] + 0x58, 4})
