// Between PES's match and go.hpp.
#include <cmath>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../pes_call.hpp"
#include "go.hpp"

#define PES_FUNCTIONS(X)                                                                                                             \
  X(140A48A30) X(140A48A10) X(140A489F0) X(140A48910) X(140A3E190) X(140A62EA0) X(140A627E0) X(140A62690) X(140A57800) X(140439E50) \
  X(140A57710) X(1404583B0) X(141E532D0) X(141E532E0) X(140A6C6D0) X(140A75740) X(140A6CF70) X(140A4C750) X(140A907C0)              \
  X(140A90D80) X(140A92D40) X(14043A0A0) X(140A64680) X(14044E0D0) X(14044E020) X(140458740) X(140481B00)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::go_for_ball::Event;
using pes::go_for_ball::Move;
using pes::go_for_ball::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };

constexpr uint64_t kAskedMatch = 0x3B8;  // what is asked: a pointer to a pointer to the match's AI
constexpr uint64_t kTeamsAnalysis = 0x18, kTeamsBallEvents = 0xE0;
constexpr uint64_t kAnalysisRanking = 0x24840, kAnalysisDistances = 0x24710, kAnalysisDepth = 0x247BE, kAnalysisMasks = 0x253C4;
constexpr uint64_t kMatchTick = 0x1198, kMatchKind = 0x116C, kMatchOnPitch = 0x1748;
constexpr uint64_t kTeamMan78 = 0x78, kMotionPosition = 0x55C, kMotionMove = 0x5D0, kRecordPoint = 0x1414, kRecordNote = 0x20, kBallFlag = 0x80;
constexpr uint64_t kNoteText = 0x1425CC048;  // a constant of the program, handed to 0x140A64680
// PES's places in its frame for what its functions write.
constexpr uint64_t kFrame = 0x1D8, kKeeperAt = 0x38, kBallNow = 0x50, kBallThen = 0x80, kMeAt = 0x90, kCross = 0xA0, kKeeperThen = 0xB8,
                   kMeThen = 0xC8, kVelocity = 0xD8, kMyVelocity = 0xE4, kFlagSlot = 0x1E8, kBearing = 0x1F8;

class PesMatch final : public pes::go_for_ball::Match {
 public:
  // PES reads his side's team, his motion and his record first and keeps them.
  PesMatch(PesState& s, uint64_t asked, uint32_t man)
      : s_(s), asked_(asked), frame_(s.gpr[RSP]), match_(At<uint64_t>(Main() + pes::carrier::kMainMatch)),
        ball_(At<uint64_t>(Main() + pes::carrier::kMainBall)), teams_(Teams()), events_(At<uint64_t>(teams_ + kTeamsBallEvents)),
        analysis_(At<uint64_t>(teams_ + kTeamsAnalysis)), man_(man) {
    const int side = man >= 11 && man < 22 ? 1 : 0;
    const uint64_t team = Ask<uint64_t>(pes_fn_140A48A30, Main(), side);
    motion_ = Motion(man);
    record_ = Ask<uint64_t>(pes_fn_140A489F0, Main(), man);
    man78_ = At<uint32_t>(team + kTeamMan78);
  }

  uint32_t Tick() override { return At<uint32_t>(match_ + kMatchTick); }
  bool InPlayKind() override { return At<int32_t>(match_ + kMatchKind) == 1; }
  Event LastEvent() override {
    const uint64_t e = EventRecord();
    return {At<int32_t>(e), At<uint32_t>(e + 0x10)};
  }
  uint32_t ManOfEvent() override {
    const uint64_t teams = Teams();
    return Ask<uint32_t>(pes_fn_140A62EA0, teams, At<uint64_t>(EventRecord() + 4));
  }
  uint32_t BallHolder() override { return Ask<uint32_t>(pes_fn_140A627E0, Teams(), 0); }
  uint32_t Keeper(int side) override { return Ask<uint32_t>(pes_fn_140A62690, Teams(), side); }
  Move DoingOf(uint32_t man) override {
    const uint64_t doing = Ask<uint64_t>(pes_fn_140A48910, Main(), man);
    return {At<int8_t>(doing + 1), int16_t(uint16_t(At<uint16_t>(doing + 0x22) - At<uint16_t>(doing + 0x1A)))};
  }
  void ReadRecord(uint32_t man) override { Ask<void>(pes_fn_140A489F0, Main(), man); }
  void Motions(uint32_t keeper) override { keeper_motion_ = Motion(keeper); }
  Vec3 KeeperPlace() override { return Keep(kKeeperAt, At<Vec3>(keeper_motion_ + kMotionPosition)); }
  Vec3 MyPlace() override { return Keep(kMeAt, At<Vec3>(motion_ + kMotionPosition)); }
  Vec3 BallNow() override { return Keep(kBallNow, At<Vec3>(Ask<uint64_t>(pes_fn_140A57800, ball_))); }
  float BallOffKeeper(const Vec3&, const Vec3&) override {
    const uint64_t bearing = Ask<uint64_t>(pes_fn_140439E50, frame_ + kBearing, frame_ + kBallNow, frame_ + kKeeperAt);
    const uint64_t way = Ask<uint64_t>(pes_fn_140A57710, ball_);
    return Ask<float>(pes_fn_1404583B0, way, bearing);
  }
  bool LookCrosses(int16_t tick, const Vec3&, const Vec3&, const Vec3&, float margin, bool& stop) override {
    const int32_t t = tick;
    const float keeper_speed = Speed(keeper_motion_, kVelocity);
    Ask<void>(pes_fn_140A75740, keeper_motion_, frame_ + kKeeperThen, t, frame_ + kKeeperAt, keeper_speed, uint8_t(0));
    const float my_speed = Speed(motion_, kMyVelocity);
    Ask<void>(pes_fn_140A75740, motion_, frame_ + kMeThen, t, frame_ + kMeAt, my_speed, uint8_t(0));
    Keep(kBallThen, At<Vec3>(Ask<uint64_t>(pes_fn_140A6CF70, ball_, t)));
    if (!Ask<bool>(pes_fn_140A4C750, Teams())) {
      stop = true;
      return false;
    }
    if (Ask<int32_t>(pes_fn_140A907C0, frame_ + kBearing, frame_ + kFlagSlot, frame_ + kBallNow, frame_ + kBallThen, frame_ + kKeeperThen, margin) > 0)
      return true;
    At<Vec3>(frame_ + kCross) = Vec3{};
    if (Ask<bool>(pes_fn_140A90D80, frame_ + kCross, frame_ + kKeeperAt, frame_ + kKeeperThen, frame_ + kBallNow, frame_ + kBallThen)) return true;
    return Ask<bool>(pes_fn_140A90D80, frame_ + kCross, frame_ + kMeAt, frame_ + kMeThen, frame_ + kBallNow, frame_ + kBallThen);
  }
  float Atan2(float x, float z) override { return Ask<float>(pes_fn_140A92D40, x, z); }
  float AngleBetween(float a, float b) override { return Ask<float>(pes_fn_14043A0A0, a, b); }
  void Note64680() override { Ask<void>(pes_fn_140A64680, kNoteText); }
  uint32_t SecondOfTicks() override { return Ask<uint32_t>(pes_fn_141E532E0); }
  uint32_t SideMan78() override { return man78_; }
  float BallHeight() override { return At<float>(Ask<uint64_t>(pes_fn_140A57800, ball_) + 4); }
  float BallObjectHeight() override { return At<float>(ball_ + 4); }
  float Reach(uint32_t man) override { return Ask<float>(pes_fn_14044E0D0, analysis_, man); }
  int32_t RankedMan(int side, uint32_t nth) override { return At<int32_t>(analysis_ + kAnalysisRanking + (side * 11 + nth) * 8); }
  bool OnPitch(uint32_t man) override { return At<uint8_t>(match_ + kMatchOnPitch + man) != 0; }
  bool Masked(int side, int which, uint32_t man) override {
    const uint32_t mask = At<uint32_t>(analysis_ + kAnalysisMasks + (side * 4 + which) * 4);
    return mask != 0 && (mask >> (man & 31) & 1);
  }
  int32_t OtherRankedMan(int side) override { return At<int32_t>(Other(side)); }
  float OtherRankedSquared(int side) override { return At<float>(Other(side) + 4); }
  float OtherSecondSquared(int side) override {
    const int other = side < 2 ? side ^ 1 : 0;
    const bool indexed = side >= 2 || other < 2;
    return At<float>(analysis_ + kAnalysisRanking + (indexed ? 8 + (side < 2 ? other * 88 : 0) : 0) + 4);
  }
  float RankedSquaredFrom(uint32_t man) override { return Ask<float>(pes_fn_14044E020, analysis_ + kAnalysisRanking, man); }
  bool MovingNot62(uint32_t man) override {
    opponent_motion_ = Motion(man);
    return At<int32_t>(opponent_motion_ + kMotionMove) != 62;
  }
  float TurnedFromPoint() override {
    const float slowest = 0.6944444179534912f / Ask<float>(pes_fn_141E532D0);
    const float runs = Ask<float>(pes_fn_140458740, motion_, slowest);
    const uint64_t bearing = Ask<uint64_t>(pes_fn_140439E50, frame_ + kBearing, motion_ + kMotionPosition, record_ + kRecordPoint);
    return Ask<float>(pes_fn_140481B00, bearing, runs);
  }
  int RecordNote20(uint32_t man) override { return At<int32_t>(Ask<uint64_t>(pes_fn_140A489F0, Main(), man) + kRecordNote); }
  float NearestOfOtherList(bool second_side) override { return At<float>(analysis_ + kAnalysisDistances + (second_side ? 88 : 0)); }
  float RankedOwnSquared(uint32_t man) override {
    const uint32_t index = At<uint8_t>(analysis_ + kAnalysisDepth + man) + (man >= 11 ? 11 : 0);
    return At<float>(analysis_ + kAnalysisDistances + index * 8);
  }
  bool BallFlag80() override { return At<uint8_t>(ball_ + kBallFlag) == 1; }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  static uint64_t Main() { return At<uint64_t>(pes::carrier::kMatchMain); }
  uint64_t Teams() const { return At<uint64_t>(At<uint64_t>(asked_ + kAskedMatch)); }
  uint64_t Motion(uint32_t man) { return Ask<uint64_t>(pes_fn_140A48A10, Main(), man); }
  uint64_t EventRecord() { return Ask<uint64_t>(pes_fn_140A3E190, events_, 0); }
  Vec3 Keep(uint64_t place, const Vec3& v) {
    At<Vec3>(frame_ + place) = v;
    return v;
  }
  float Speed(uint64_t motion, uint64_t place) {
    const float slowest = 0.6944444179534912f / Ask<float>(pes_fn_141E532D0);
    const Vec3& v = At<Vec3>(Ask<uint64_t>(pes_fn_140A6C6D0, motion, frame_ + place, slowest));
    return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
  }
  uint64_t Other(int side) const {
    const int other = side < 2 ? side ^ 1 : 0;
    return analysis_ + kAnalysisRanking + (other < 2 ? other * 88 : 0);
  }

  PesState& s_;
  uint64_t asked_, frame_, match_, ball_, teams_, events_, analysis_;
  uint32_t man_, man78_ = 0;
  uint64_t motion_ = 0, record_ = 0, keeper_motion_ = 0, opponent_motion_ = 0;
};

// (asked, man) -> al
void GoesForTheBall(PesState& s) {
  const uint64_t asked = s.gpr[RCX];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] -= kFrame;
  PesMatch match(s, asked, man);
  const bool goes = pes::go_for_ball::GoesForTheBall(match, pes::go_for_ball::kStock, man);
  s.gpr[RSP] += kFrame;
  s.gpr[RAX] = goes;
}

}  // namespace

PES_REPLACE_ANSWERS(1405B5A00, GoesForTheBall, 1)
