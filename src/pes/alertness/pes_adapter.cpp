// Between PES's match and alertness.hpp (0x1409F3930).
#include <cmath>
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "alertness.hpp"

#define PES_FUNCTIONS(X) X(140A48A10) X(140A489F0) X(140A48A30) X(141E53810) X(1405CE4E0) X(140A53F90) X(140A57800) X(140A62D20) X(140A48910) \
  X(141E532D0) X(141E532E0) X(140A6CF70) X(140458740) X(14043A020) X(140A627E0) X(140A3C8F0) X(140A3E190) X(140439E50) X(140A71540)            \
  X(14043A0A0) X(140A62690) X(140A75BE0) X(140A76240) X(140A489A0) X(140A6E320)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x138;
constexpr uint64_t kTraceJudging = 0x14263D718, kTraceJudged = 0x14263D798;  // PES's own texts
constexpr uint64_t kAskerAi = 0x38, kAskerMe = 0x04, kAiAnalysis = 0x18, kAiEvents = 0xE0;
constexpr uint64_t kSecondHanded = 0x8CC, kSecondEvent = 0x874, kSecondWord878 = 0x878, kThirdPoint = 0x20;
constexpr uint64_t kMotionLevel = 0x608, kInfoByte1454 = 0x1454;
constexpr uint64_t kTeamForward = 0x254, kTeamByte255 = 0x255, kTeamHeldFor = 0x218, kTeamFlagB6DE = 0xB6DE;
constexpr uint64_t kAnalysisBall = 0x2482C, kAnalysisNearestOfSide = 0x2470C, kAnalysisPress = 0x251FA;
constexpr uint64_t kAnalysisNearest = 0x22E4C, kNearestOfOneMan = 200, kNearestOfOneSide = 0x58;
constexpr uint64_t kMatchState = 0x116C, kMatchState1168 = 0x1168, kMatchClock = 0x1198, kMatch11A0 = 0x11A0, kMatchStep = 0x11D4,
                   kMatchRestart = 0x1554, kMatchTaker = 0x173C, kMatchByte1775Is = 0x1775;
constexpr uint64_t kFieldBoxHalfWidth = 0x1C, kRecordMove = 1, kRecordMarks = 8, kRecordFrame = 0x1A, kRecordContact = 0x1C;
constexpr uint64_t kKickMovesMarked = 0x4001B80000000;  // of the moves up to 50

class Subject {
 public:
  Subject(PesState& s, uint64_t asker, uint64_t second, uint64_t third, uint64_t body)
      : s_(s), asker_(asker), second_(second), third_(third), body_(body), me_at_(asker + kAskerMe),
        sim_(At<uint64_t>(Main() + kMainBall)), match_(At<uint64_t>(Main() + kMainMatch)), ai_(At<uint64_t>(asker + kAskerAi)),
        analysis_(At<uint64_t>(ai_ + kAiAnalysis)), events_(At<uint64_t>(ai_ + kAiEvents)), field_(At<uint64_t>(Main() + kMainField)),
        motion_(Motion(At<uint32_t>(me_at_))), info_(Call<uint64_t>(s, pes_fn_140A489F0, Main(), At<uint32_t>(me_at_))),
        side_(uint32_t(SideOf(At<uint32_t>(me_at_)))), team_(Team(side_)) {
    motion_level_ = At<int32_t>(motion_ + kMotionLevel);
    Trace(kTraceJudging, motion_level_);
  }

  uint32_t Me() const { return At<uint32_t>(me_at_); }
  bool SettledByPes() { return Call<bool>(s_, pes_fn_140A53F90, ai_, me_at_); }
  void Trace(uint64_t text, int value) {
    const uint64_t shown = Call<uint64_t>(s_, pes_fn_141E53810, value);
    Call(s_, pes_fn_1405CE4E0, Me(), text, shown);
  }
  int Handed() const { return At<int32_t>(second_ + kSecondHanded); }
  float SquaredFromTheBall() { return squared_ = SquaredFromTheBallNow(); }
  float SquaredFromTheBallNow() {
    const Vec3& ball = At<Vec3>(Call<uint64_t>(s_, pes_fn_140A57800, sim_));
    const Vec3& at = At<Vec3>(body_ + kMotionPosition);
    const float x = at.x - ball.x, z = at.z - ball.z;
    return z * z + x * x;
  }
  uint8_t MatchByte1775() const { return At<uint8_t>(match_ + kMatchByte1775Is); }
  bool IsBusyElsewhere() { return Call<uint32_t>(s_, pes_fn_140A62D20, ai_, Me()) != 0; }  // INF
  bool IsADeadBallOfKind6OrState9() const {
    return (At<int32_t>(match_ + kMatchState) == 3 && At<int32_t>(match_ + kMatchRestart) == 6) || At<int32_t>(match_ + kMatchState1168) == 9;
  }
  int32_t MatchState() const { return At<int32_t>(match_ + kMatchState); }
  bool MatchStateIsOne() const { return MatchState() == 1; }
  int32_t Restart() const { return At<int32_t>(match_ + kMatchRestart); }
  uint32_t Taker() const { return At<uint32_t>(match_ + kMatchTaker); }
  int32_t Word11D4() const { return At<int32_t>(match_ + kMatchStep); }
  bool IsOnHisSide(uint32_t man) const { return uint32_t(int32_t(man) >= kTeamSize) == side_; }
  bool IsTheTakerOnHisSide() const { return uint32_t(SideOf(Taker())) == side_; }
  uint8_t TakersMove() { return At<uint8_t>(Record(Taker()) + kRecordMove); }
  bool TeamByte255() { return At<uint8_t>(Team(side_) + kTeamByte255) != 0; }
  bool TeamHasHadItForASecond() {
    const float held = float(At<uint32_t>(team_ + kTeamHeldFor));
    return held > Call<float>(s_, pes_fn_141E532D0);
  }
  float BallHeightSoon() {
    const uint32_t ticks = Call<uint32_t>(s_, pes_fn_141E532E0) >> 3;
    return At<Vec3>(Call<uint64_t>(s_, pes_fn_140A6CF70, sim_, ticks)).y;
  }
  float BallHeightNext() { return At<Vec3>(Call<uint64_t>(s_, pes_fn_140A6CF70, sim_, 1)).y; }
  float BallHeight() { return At<Vec3>(Call<uint64_t>(s_, pes_fn_140A57800, sim_)).y; }
  int32_t Event() const { return At<int32_t>(second_ + kSecondEvent); }
  float DegreesHeRunsFromWhereHeLooks() {
    constexpr float kSlowest_mPerS = 0.6944444179534912f;  // 2.5 km/h as PES has it (2.5f / 3.6f is one step above)
    const float slowest = kSlowest_mPerS / Call<float>(s_, pes_fn_141E532D0);
    const float runs = Call<float>(s_, pes_fn_140458740, motion_, slowest);
    return Call<float>(s_, pes_fn_14043A020, runs, motion_ + kMotionFacing);
  }
  bool IsTheTakerAboutToKick() {
    const uint64_t record = Record(Taker());
    const int move = At<int8_t>(record + kRecordMove);
    const uint32_t frame = At<uint16_t>(record + kRecordFrame), contact = At<uint16_t>(record + kRecordContact);
    if (uint32_t(move) > 50 || !(kKickMovesMarked >> move & 1)) return false;
    return Call<float>(s_, pes_fn_141E532D0) + float(frame) > float(contact);
  }
  uint32_t BallCarrier() { return Call<uint32_t>(s_, pes_fn_140A627E0, ai_, 0); }
  bool TeamFlag() const { return At<uint8_t>(team_ + kTeamFlagB6DE) != 0; }
  float NearestOpponentSquared() const {
    const uint32_t other = side_ < 2 ? side_ ^ 1 : 0;
    return At<float>(analysis_ + kAnalysisNearestOfSide + (other < 2 ? other * kNearestOfOneSide : 0) + 4);
  }
  bool IsUpFromHisOwnBox() {
    const float way = float(At<int8_t>(Team(side_) + kTeamForward));
    return way * At<Vec3>(body_ + kMotionPosition).x > -At<float>(field_ + kFieldBoxLine);
  }
  bool IsWiderThanTheBox() const { return std::fabs(At<Vec3>(body_ + kMotionPosition).z) > At<float>(field_ + kFieldBoxHalfWidth); }
  bool SideMayPress() const { return At<uint8_t>(analysis_ + kAnalysisPress + side_) != 0; }  // INF
  bool IsHeTakingRestart5() {
    return MatchState() == 3 && Restart() == 5 && Call<bool>(s_, pes_fn_140A3C8F0, match_, Me());
  }
  bool IsTheLastEventOlderThan(float seconds) {
    const uint64_t event = Call<uint64_t>(s_, pes_fn_140A3E190, events_, 0);
    const uint32_t age = At<uint32_t>(match_ + kMatchClock) - At<uint32_t>(event + 0x10);
    return age > uint32_t(int64_t(Call<float>(s_, pes_fn_141E532D0) * seconds + 0.5f));
  }
  float SquaredToTheBallAsAnalysed() const {
    const Vec3 &at = At<Vec3>(body_ + kMotionPosition), &ball = At<Vec3>(analysis_ + kAnalysisBall);
    const float z = at.z - ball.z, x = at.x - ball.x;
    return z * z + x * x;
  }
  bool IsHisWayTowardsTheBall(float degrees) {
    float to_point = 0, to_ball = 0;
    Call(s_, pes_fn_140439E50, AddressOf(to_point), body_ + kMotionPosition, third_ + kThirdPoint);
    const float first = to_point;
    Call(s_, pes_fn_140439E50, AddressOf(to_ball), body_ + kMotionPosition, analysis_ + kAnalysisBall);
    const float heading = Call<float>(s_, pes_fn_140A71540, analysis_, At<uint8_t>(team_ + kTeamForward));
    if (!(degrees > std::fabs(Call<float>(s_, pes_fn_14043A0A0, first, heading)))) return false;
    return degrees > std::fabs(Call<float>(s_, pes_fn_14043A0A0, to_ball, heading));
  }
  int MotionLevel() const { return motion_level_; }
  bool IsDeepBeforeHisOwnBox(float metres) {
    const float way = float(At<int8_t>(Team(side_) + kTeamForward));
    return -(At<float>(field_ + kFieldBoxLine) - metres) > way * At<Vec3>(body_ + kMotionPosition).x;
  }
  bool IsInMove51Or52() const { return uint32_t(At<int32_t>(body_ + kMotionAction) - 0x33) <= 1; }
  bool IsCalledOn() {
    uint32_t nobody = 0xFF;
    return Call<bool>(s_, pes_fn_140A53F90, At<uint64_t>(asker_ + kAskerAi), AddressOf(nobody));
  }
  bool IsAManOnMove65() {
    uint32_t man = Call<uint32_t>(s_, pes_fn_140A62690, ai_, 0);
    if (man > 21) man = Call<uint32_t>(s_, pes_fn_140A62690, ai_, 1);
    if (man > 21) return false;
    return At<uint8_t>(Record(man) + kRecordMove) == 0x41;
  }
  void AsksTheTickRate() { Call<float>(s_, pes_fn_141E532D0); }
  int32_t Word878OfTheSecond() const { return At<int32_t>(second_ + kSecondWord878); }
  uint8_t Word878OfTheThird() const { return At<uint8_t>(third_ + kSecondWord878); }
  int32_t CountOfHisAsker() { return Call<int32_t>(s_, pes_fn_140A75BE0, body_); }  // OPEN what it counts
  bool HasByte1454() const { return At<uint8_t>(info_ + kInfoByte1454) != 0; }
  float SquaredToHisTarget() {
    const Vec3& target = At<Vec3>(Call<uint64_t>(s_, pes_fn_140A76240, motion_));
    const Vec3& at = At<Vec3>(motion_ + kMotionPosition);
    const float x = at.x - target.x, z = at.z - target.z;
    return z * z + x * x;
  }
  void AsksHisRecords() {
    Record(Me());
    Call<uint64_t>(s_, pes_fn_140A489A0, Main(), Me());
  }
  bool IsTheTakersMoveMarked() { return (At<uint32_t>(Record(Taker()) + kRecordMarks) >> 26 & 1) != 0; }
  bool TakesTheTakersMoveNoOrder() { return Call<bool>(s_, pes_fn_140A6E320, int32_t(At<int8_t>(Record(Taker()) + kRecordMove))); }
  float NearestOpponentToHimSquared() const {
    const uint32_t other = side_ < 2 ? side_ ^ 1 : 0;
    const uint64_t analysis = At<uint64_t>(At<uint64_t>(asker_ + kAskerAi) + kAiAnalysis);
    const uint64_t record = analysis + kAnalysisNearest + (int32_t(Me()) < kPlayers ? int64_t(int32_t(Me())) * kNearestOfOneMan : 0);
    return At<float>(record + (other < 2 ? other * kNearestOfOneSide : 0) + 4);
  }

 private:
  uint64_t Motion(uint32_t man) { return Call<uint64_t>(s_, pes_fn_140A48A10, Main(), man); }
  uint64_t Team(uint32_t side) { return Call<uint64_t>(s_, pes_fn_140A48A30, Main(), side); }
  uint64_t Record(uint32_t man) { return Call<uint64_t>(s_, pes_fn_140A48910, Main(), man); }

  PesState& s_;
  const uint64_t asker_, second_, third_, body_, me_at_, sim_, match_, ai_, analysis_, events_, field_, motion_, info_;
  const uint32_t side_;
  const uint64_t team_;
  int32_t motion_level_ = 0;
  float squared_ = 0;
};

// (the asker: me at +4, computer's team at +0x38; a second record; a third; the man's body)
void HowAlertIsHe(PesState& s) {
  const pes::alertness::Numbers n;
  const uint64_t asker = s.gpr[RCX], second = s.gpr[RDX], third = s.gpr[R8], body = s.gpr[R9], entry = s.gpr[RSP];
  s.gpr[RSP] = entry - kFrame;
  const int handed = At<int32_t>(second + kSecondHanded);
  Subject man(s, asker, second, third, body);
  int level = man.SettledByPes() ? 7 : handed != pes::alertness::kDecidedAlready ? handed : pes::alertness::Judge(man, n);
  level = pes::alertness::AtAStoppage(man, level, n);
  man.Trace(kTraceJudged, level);
  s.gpr[RSP] = entry, s.gpr[RAX] = uint32_t(level);
}

}  // namespace

PES_REPLACE_ANSWERS(1409F3930, HowAlertIsHe, 4)
