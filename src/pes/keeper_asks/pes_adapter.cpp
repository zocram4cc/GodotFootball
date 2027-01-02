// Between PES's match and asks.hpp.
#include <cmath>
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "asks.hpp"

#define PES_FUNCTIONS(X)                                                                                                            \
  X(140A3E190) X(140A6CBD0) X(140A48A10) X(140A57650) X(141E532D0) X(141E532E0) X(140A6CF70) X(140439EF0) X(14043A0A0)             \
  X(1405082D0) X(140507770) X(140A489F0) X(140A48910) X(140A6E050) X(140A4D350) X(14124DAD0) X(140A6D400) X(140A48A30)             \
  X(140A71480) X(140A57450) X(14046F230) X(140A71440) X(140A71240) X(14043A020)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::keeper_asks;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kTurnPlayer = 0x04, kTurnTeams = 0x38, kEventsPoint = 0x50, kMotionFacing = 0x554;
constexpr uint64_t kAnalysisNearest = 0x24710, kAnalysisNearestPlace = 0x247BE, kAnalysisFromTheBall = 0x247D4, kAnalysisTarget = 0x2482C,
                   kAnalysisShot = 0x24840, kNearestBytes = 8;
constexpr uint64_t kRecordNotedFor = 0x1438, kCardHeightCm = 0x31, kClipKind = 0x01, kClipFrame = 0x1A, kClipContact = 0x1C,
                   kTeamDirection = 0x254;

class Asked {
 public:
  Asked(PesState& s, uint64_t frame) : s_(s), entry_(s.gpr[RSP]) { s_.gpr[RSP] = entry_ - frame; }
  ~Asked() { s_.gpr[RSP] = entry_; }
  int32_t TicksPerSecond() { return Ask<int32_t>(pes_fn_141E532E0); }
  float TicksPerSecondAsNumber() { return Ask<float>(pes_fn_141E532D0); }
  float Reach(int which, float ratio) { return Ask<float>(pes_fn_140A6D400, which, ratio); }

 protected:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  static uint64_t Ball() { return At<uint64_t>(Main() + kMainBall); }

  PesState& s_;
  const uint64_t entry_;
};

// --- 0x140590AE0 (the teams, a player)

class Dropping : public Asked {
 public:
  static constexpr uint64_t kFrame = 0x58, kPointBelow = 0x38;
  Dropping(PesState& s) : Asked(s, kFrame), teams_(s.gpr[RCX]), player_(uint32_t(s.gpr[RDX])) {}

  Vec3 LastEventPoint() {
    const uint64_t event = Ask<uint64_t>(pes_fn_140A3E190, At<uint64_t>(teams_ + kTeamsBallEvents), 0);
    Ask<void>(pes_fn_140A6CBD0, event + kEventsPoint, entry_ - kPointBelow);
    return At<Vec3>(entry_ - kPointBelow);
  }
  void Look() { motion_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), player_); }
  float SquaredFromHim(const Vec3& point) const {
    const Vec3& his = At<Vec3>(motion_ + kMotionPosition);
    const float x = his.x - point.x, z = his.z - point.z;
    return z * z + x * x;
  }
  float BallSpeed() {
    ball_ = Ball();
    return Ask<float>(pes_fn_140A57650, ball_, 0u);
  }
  const Vec3& BallAt(uint32_t tick) {
    last_ = Ask<uint64_t>(pes_fn_140A6CF70, ball_, tick);
    return At<Vec3>(last_);
  }
  float OffHisFacing() {
    const float facing = At<float>(motion_ + kMotionFacing);
    const float bearing = Ask<float>(pes_fn_140439EF0, motion_ + kMotionPosition, last_);
    return std::abs(Ask<float>(pes_fn_14043A0A0, facing, bearing));
  }

 private:
  const uint64_t teams_;
  const uint32_t player_;
  uint64_t motion_ = 0, ball_ = 0, last_ = 0;
};

// --- 0x1405083A0 (his turn)

class Meeting : public Asked {
 public:
  static constexpr uint64_t kFrame = 0x88, kTargetBelow = 0x68;
  Meeting(PesState& s)
      : Asked(s, kFrame), turn_(s.gpr[RCX]), me_(At<uint32_t>(turn_ + kTurnPlayer)),
        side_(int32_t(me_) >= kTeamSize && int32_t(me_) < kPlayers) {}

  uint8_t UnknownOfHisTurn() { return Ask<uint8_t>(pes_fn_1405082D0, turn_); }  // OPEN
  uint32_t TicksOfHisHands() {
    teams_ = At<uint64_t>(turn_ + kTurnTeams);
    constexpr int kOfHisDive = 67;
    const uint32_t ticks = Ask<uint32_t>(pes_fn_140507770, teams_, me_, kOfHisDive);
    analysis_ = At<uint64_t>(teams_ + kTeamsAnalysis);
    return ticks;
  }
  uint32_t FirstOfTheOtherSide() const { return FirstOf(side_ ^ 1); }
  uint32_t FirstOfHisSide() const { return FirstOf(side_); }
  float TicksNotedFor(uint32_t player) {
    return float(At<int32_t>(Ask<uint64_t>(pes_fn_140A489F0, Main(), player) + kRecordNotedFor));
  }
  float HeightWhereHeMeetsIt(uint32_t man) {
    const uint64_t ball = Ball();
    const uint64_t clip = Ask<uint64_t>(pes_fn_140A48910, Main(), man);
    const bool strikes = Ask<uint8_t>(pes_fn_140A6E050, uint32_t(int32_t(At<int8_t>(clip + kClipKind)))) != 0;
    const uint16_t contact = strikes ? At<uint16_t>(clip + kClipContact) : uint16_t(0);
    const uint16_t frame = contact ? At<uint16_t>(clip + kClipFrame) : uint16_t(0);
    uint32_t tick = 0;
    if (contact == 0 || frame > contact) {
      At<Vec3>(entry_ - kTargetBelow) = At<Vec3>(analysis_ + kAnalysisTarget);
      tick = Ask<uint32_t>(pes_fn_140A4D350, ball, entry_ - kTargetBelow);
    } else if (contact > frame) {
      const uint16_t left = uint16_t(contact - frame);
      tick = left < kLookAhead ? left : kLookAhead - 1;
    }
    return At<Vec3>(Ask<uint64_t>(pes_fn_140A6CF70, ball, tick)).y;
  }
  int HeightCm(uint32_t man) {
    return At<uint8_t>(Ask<uint64_t>(pes_fn_14124DAD0, Ask<uint64_t>(pes_fn_140A489F0, Main(), man)) + kCardHeightCm);
  }

 private:
  uint32_t FirstOf(uint32_t side) const { return At<uint32_t>(analysis_ + kAnalysisShot + side * kTeamSize * kNearestBytes); }

  const uint64_t turn_;
  const uint32_t me_, side_;
  uint64_t teams_ = 0, analysis_ = 0;
};

// --- 0x1421153C0 (his turn, the man who has the ball)

class Bringing : public Asked {
 public:
  static constexpr uint64_t kFrame = 0x78, kVelocityBelow = 0x58;
  static constexpr uint64_t kNumberAbove = 0x08;  // in the caller's room, as PES has it
  Bringing(PesState& s)
      : Asked(s, kFrame), turn_(s.gpr[RCX]), me_(At<uint32_t>(turn_ + kTurnPlayer)),
        side_(int32_t(me_) >= kTeamSize && int32_t(me_) < kPlayers) {}

  uint32_t Me() const { return me_; }
  void LookAtHisGoal() {
    ball_ = Ball();
    const uint64_t teams = At<uint64_t>(turn_ + kTurnTeams);
    analysis_ = At<uint64_t>(teams + kTeamsAnalysis);
    direction_ = At<uint8_t>(Ask<uint64_t>(pes_fn_140A48A30, Main(), side_) + kTeamDirection);
  }
  float BallFromHisGoal() { return std::sqrt(Ask<float>(pes_fn_140A71480, analysis_, direction_)); }
  bool HasAPlaceNearTheBall() const { return me_ < uint32_t(kPlayers); }
  float SquaredInThatPlace() const {
    const int32_t me = int32_t(me_);
    const int first = me >= kTeamSize ? kTeamSize : 0;
    return At<float>(analysis_ + kAnalysisNearest + (At<uint8_t>(analysis_ + me + kAnalysisNearestPlace) + first) * kNearestBytes);
  }
  // Its place in the list of HIS side (PES reads the other man there too).
  float TicksToTheShot(uint32_t player) const {
    const uint32_t nth = player < uint32_t(kPlayers) ? player % kTeamSize : 0;
    return At<float>(analysis_ + kAnalysisShot + (side_ * kTeamSize + nth) * kNearestBytes + 4);
  }
  float BallOffHisWay() {
    const uint64_t velocity = Ask<uint64_t>(pes_fn_140A57450, ball_, entry_ - kVelocityBelow, 0);
    const uint64_t way = Ask<uint64_t>(pes_fn_14046F230, velocity, entry_ + kNumberAbove);
    const float from = At<float>(analysis_ + int64_t(int32_t(me_)) * 4 + kAnalysisFromTheBall);
    return std::abs(Ask<float>(pes_fn_14043A0A0, At<float>(way), from));
  }
  float HisGoalBearingOffGoalward() {
    const uint64_t bearings = Ask<uint64_t>(pes_fn_140A71440, analysis_, direction_);
    const float his = At<float>(bearings + int64_t(int32_t(me_)) * 4);
    const float goalward = Within360(Within360(Ask<float>(pes_fn_140A71240, analysis_, direction_)) + 180);
    At<float>(entry_ + kNumberAbove) = goalward;
    return Ask<float>(pes_fn_14043A020, his, entry_ + kNumberAbove);
  }

 private:
  static float Within360(float degrees) {
    if (0 > degrees) return degrees + 360;
    if (!(degrees < 360)) return degrees - 360;
    return degrees;
  }

  const uint64_t turn_;
  const uint32_t me_, side_;
  uint64_t ball_ = 0, analysis_ = 0;
  uint8_t direction_ = 0;
};

void DropsBeforeHim(PesState& s) {
  bool yes;
  {
    Dropping he(s);
    yes = AHighBallDropsBeforeHim(he);
  }
  s.gpr[RAX] = yes;
}
void MetSoon(PesState& s) {
  bool yes;
  {
    Meeting he(s);
    yes = AHighBallIsMetSoon(he);
  }
  s.gpr[RAX] = yes;
}
void BroughtToHim(PesState& s) {
  const uint64_t holder = s.gpr[RDX];
  bool yes;
  {
    Bringing he(s);
    yes = HisOwnManBringsItToHim(he, At<uint32_t>(holder));
  }
  s.gpr[RAX] = yes;
}

}  // namespace

PES_REPLACE_ANSWERS(140590AE0, DropsBeforeHim, 1)
PES_REPLACE_ANSWERS(1405083A0, MetSoon, 1)
PES_REPLACE_ANSWERS(1421153C0, BroughtToHim, 1)
