// Between PES's match and way.hpp (0x142108630).
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "way.hpp"

#define PES_FUNCTIONS(X)                                                                                                                     \
  X(14063C560) X(14063A290) X(140A48A30) X(140A489F0) X(140A48A10) X(140477130) X(140A57800) X(14124DAD0) X(140A57720) X(140A6D0D0)          \
  X(140A6CF30) X(140A8F890) X(140A57450) X(14046F230) X(140470D60) X(140439E50) X(14043A0A0) X(140A92C80) X(140A4C7A0) X(140A714E0)          \
  X(140A638C0) X(140474C40) X(140439FE0) X(140A58320) X(1421085B0) X(141587AA0) X(1405D06C0) X(141E532E0) X(14063D2F0) X(1421B7D40)          \
  X(140A8F7C0) X(140470D00) X(1404F6700) X(14043A020) X(14063CD80)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::keeper_clear_way;
using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x388;  // PES's stack below its caller's: what it calls runs there
// What PES lends its callees lies on its stack; from its frame pointer, 0x100 above the stack pointer, unless said.
constexpr uint64_t kFramePointer = 0x100, kAngle = 0x74;  // from the stack pointer
constexpr int64_t kWho = 0x60, kAim = 0x120, kAimPoint = -0x80, kCopy = -0x60, kMoved = -0x50, kTurn = -0x40, kLent = -0x30, kOut = 0x08,
                  kOut2 = 0x04, kObject = 0x10, kCourse = 0xC0, kInit = 0xC4, kList = 0xC8;
// What 0x14063C560 says of the kicker, and 0x14063A290 of the kick.
constexpr int64_t kWhoMan = kWho, kWhoSide = kWho + 0x08, kWhoHeading = kWho + 0x10, kWhoSign = kWho + 0x14;
constexpr int64_t kAimTarget = kAim + 0x40, kAimGiven = kAim + 0x6C;
constexpr uint64_t kGlobalPlayers = 0x1436F3DC8, kPlayersBall = 0x40, kPlayersField = 0x2AA8, kTeamsAnalysis = 0x18;
constexpr uint64_t kFieldHalfLength = 0x00, kFieldHalfWidth = 0x04, kFieldUnknown14 = 0x14, kFieldBoxHalfWidth = 0x1C;
constexpr uint64_t kMotionFacing = 0x554, kMotionPosition = 0x55C, kBodyHeight = 0x31, kTeamHeading = 0x250;
constexpr uint64_t kBallUnknown04 = 0x04, kBallUnknown80 = 0x80;

struct Vec {
  float x, y, z;
};

class Keeper {
 public:
  Keeper(PesState& s, uint64_t teams, uint32_t man, uint8_t flag, uint64_t stack)
      : s_(s), teams_(teams), me_(man), flag_(flag), stack_(stack), frame_(stack + kFramePointer) {}

  void LooksUp() {
    Do(pes_fn_14063C560, Slot(kWho), teams_, me_);
    Do(pes_fn_14063A290, Slot(kAim), teams_, Slot(kWho));
    analysis_ = At<uint64_t>(teams_ + kTeamsAnalysis);
    players_ = At<uint64_t>(kGlobalPlayers);
    ball_ = At<uint64_t>(players_ + kPlayersBall);
    field_ = At<uint64_t>(players_ + kPlayersField);
    team_ = Ask<uint64_t>(pes_fn_140A48A30, players_, At<uint32_t>(Slot(kWhoSide)));
    body_ = Ask<uint64_t>(pes_fn_140A489F0, At<uint64_t>(kGlobalPlayers), At<uint32_t>(Slot(kWhoMan)));
    motion_ = Ask<uint64_t>(pes_fn_140A48A10, At<uint64_t>(kGlobalPlayers), At<uint32_t>(Slot(kWhoMan)));
    facing_ = At<float>(motion_ + kMotionFacing);
    speed_ = Ask<float>(pes_fn_140477130, motion_);
    my_z_ = At<Vec>(motion_ + kMotionPosition).z;
    ball_z_ = At<Vec>(Ball()).z;
    At<Vec>(Slot(kAimPoint)) = At<Vec>(Slot(kAimTarget));
    has_aim_ = At<uint8_t>(Slot(kAimGiven)) != 0;
    height_cm_ = float(At<uint8_t>(Ask<uint64_t>(pes_fn_14124DAD0, body_) + kBodyHeight));
  }

  int Me() const { return int(me_); }
  bool HasAim() const { return has_aim_; }
  float HeightCm() const { return height_cm_; }
  float AimX() const { return At<Vec>(Slot(kAimPoint)).x; }
  float AimHeight() const { return At<Vec>(Slot(kAimPoint)).y; }
  float AimZ() const { return At<Vec>(Slot(kAimPoint)).z; }
  Vec AimPoint() const { return At<Vec>(Slot(kAimPoint)); }
  float AimHeading() const { return At<float>(Slot(kWhoHeading)); }
  float Sign() const { return At<float>(Slot(kWhoSign)); }  // which way his side attacks
  float Facing() const { return facing_; }
  float Speed() const { return speed_; }
  float MyZ() const { return my_z_; }
  float BallZ() const { return ball_z_; }
  float HalfLength() const { return At<float>(field_ + kFieldHalfLength); }
  float HalfWidth() const { return At<float>(field_ + kFieldHalfWidth); }
  float FieldUnknown14() const { return At<float>(field_ + kFieldUnknown14); }
  float BoxZ() const { return At<float>(field_ + kFieldBoxHalfWidth); }
  float TeamHeading() const { return At<float>(team_ + kTeamHeading); }

  float BallHeightNow() { return At<Vec>(Ball()).y; }
  float BallSpeedUp() { return At<Vec>(Ask<uint64_t>(pes_fn_140A57720, ball_)).y; }
  uint8_t BallFlag80() const { return At<uint8_t>(ball_ + kBallUnknown80); }
  float BallUnknown04() const { return At<float>(ball_ + kBallUnknown04); }
  bool BallWillPassClose() {
    if (!Ask<bool>(pes_fn_140A6D0D0, ball_)) return false;
    const uint64_t then = Ask<uint64_t>(pes_fn_140A6CF30, ball_, 0u);
    uint64_t ball = Ball();
    const float there = Ask<float>(pes_fn_140A8F890, ball, then);
    ball = Ball();
    return Ask<float>(pes_fn_140A8F890, ball, Slot(kAimPoint)) > there;
  }
  float BallWayDeg() {
    const uint64_t speed = Ask<uint64_t>(pes_fn_140A57450, ball_, Slot(kCopy), 0u);
    return At<float>(Ask<uint64_t>(pes_fn_14046F230, speed, Slot(kLent)));
  }
  float TurnedAimHeading(float by) { return At<float>(Ask<uint64_t>(pes_fn_140470D60, Slot(kWhoHeading), Slot(kLent), by)); }
  float WayToGoalLine(bool positive) {
    At<Vec>(Slot(kMoved)) = {positive ? HalfLength() : -HalfLength(), 0.0f, 0.0f};
    return At<float>(Ask<uint64_t>(pes_fn_140439E50, Slot(kLent), Slot(kMoved), Slot(kAimPoint)));
  }
  float Difference(float from, float to) { return Ask<float>(pes_fn_14043A0A0, from, to); }
  float Component(float deg, float length) { return Ask<float>(pes_fn_140A92C80, deg, length); }
  bool MayPullToTheMiddle() {
    return Ask<bool>(pes_fn_140A4C7A0, teams_, motion_ + kMotionPosition, At<uint32_t>(Slot(kWhoSide)));
  }

  // Man `place` of his own side's list.
  int TeamMate(int place) {
    const int side = At<int32_t>(Slot(kWhoSide));
    uint64_t entry = Ask<uint64_t>(pes_fn_140A714E0, analysis_, uint32_t(int64_t(Sign())));
    if (side < 2 && uint32_t(place) < 11) entry += uint64_t(int64_t(side) * 11 + place) * 8;
    return At<int32_t>(entry);
  }
  bool IsGoalkeeper(int man) { return Ask<bool>(pes_fn_140A638C0, teams_, uint32_t(man)); }
  float ManX(int man) { return At<Vec>(Man(man) + kMotionPosition).x; }
  float WayFromAimToMan(int man) {
    const uint64_t his = Man(man);
    return At<float>(Ask<uint64_t>(pes_fn_140474C40, Slot(kAimPoint), Slot(kOut), his + kMotionPosition));
  }
  float WayFromMeTo(int man) { return Ask<float>(pes_fn_140439FE0, analysis_, me_, uint32_t(man)); }
  int BodyKind() { return Ask<int>(pes_fn_140A58320, body_); }
  float WayFromAimTo(float x, float z) {
    At<Vec>(Slot(kTurn)) = {x, 0.0f, z};
    return At<float>(Ask<uint64_t>(pes_fn_140474C40, Slot(kAimPoint), Slot(kOut), Slot(kTurn)));
  }
  Vec MovedFromAim(float deg, float by_m) {
    At<Vec>(Slot(kMoved)) = At<Vec>(Slot(kAimPoint));
    At<float>(Slot(kTurn)) = deg;
    Do(pes_fn_140A8F7C0, Slot(kMoved), Slot(kTurn), by_m);
    return At<Vec>(Slot(kMoved));
  }

  void PreparesTheCourseTest() {
    Do(pes_fn_1421085B0, Slot(kInit));
    At<uint32_t>(Slot(kCourse)) = 255;
    Do(pes_fn_141587AA0, Slot(kInit));
  }
  void PreparesTheSweepTest() {
    At<uint32_t>(Slot(kInit)) = 0;
    for (int k = 0; k < 11; ++k) Do(pes_fn_14063CD80, Slot(kList) + k * 8);
    for (int k = 0; k < 11; ++k) At<uint64_t>(Slot(kList) + k * 8) = At<uint64_t>(Ask<uint64_t>(pes_fn_14063CD80, Slot(kLent) + 8));
    At<uint32_t>(Slot(kCourse)) = 255;
    Do(pes_fn_141587AA0, Slot(kInit));
  }
  // How many of a side can meet a ball sent that way from here: the kicker's own, or (theirs) the other.
  int Meeting(float deg, bool theirs, const Course& course, const Vec& to) {
    const uint32_t side = SideAsked(theirs);
    const uint64_t angle = Ask<uint64_t>(pes_fn_1405D06C0, Slot(kObject), deg);
    return Test(side, angle, course, to);
  }
  int MeetingAt(float deg, bool theirs, const Course& course, const Vec& to) {
    At<float>(stack_ + kAngle) = deg;
    return Test(SideAsked(theirs), stack_ + kAngle, course, to);
  }

  float SweepWay(float turned_by, float start) {
    const uint64_t from = Ask<uint64_t>(pes_fn_140470D00, Slot(kWhoHeading), Slot(kOut), start);
    return At<float>(Ask<uint64_t>(pes_fn_140470D60, from, Slot(kLent), turned_by));
  }
  float AimSideSign() { return Ask<float>(pes_fn_1404F6700, AimZ()); }
  float OffTheCentre(float way) {
    const uint64_t at = motion_ + kMotionPosition;
    At<Vec>(Slot(kTurn)) = {At<Vec>(at).x, 0.0f, 0.0f};
    const uint64_t to_middle = Ask<uint64_t>(pes_fn_140474C40, at, Slot(kOut2), Slot(kTurn));
    return Ask<float>(pes_fn_14043A020, way, to_middle);
  }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  template <typename... Arguments>
  void Do(void (*function)(PesState&), Arguments... arguments) {
    CallFromPesFrame(s_, function, arguments...);
  }
  uint64_t Slot(int64_t offset) const { return frame_ + uint64_t(offset); }
  uint64_t Ball() { return Ask<uint64_t>(pes_fn_140A57800, ball_); }
  uint64_t Man(int man) { return Ask<uint64_t>(pes_fn_140A48A10, At<uint64_t>(kGlobalPlayers), uint32_t(man)); }
  uint32_t SideAsked(bool theirs) const {
    const int32_t side = At<int32_t>(Slot(kWhoSide));
    return theirs ? uint32_t(side == 0) : uint32_t(side);
  }
  int Test(uint32_t side, uint64_t angle, const Course& course, const Vec& to) {
    At<Vec>(Slot(kCopy)) = to;
    const uint32_t ticks = Ask<uint32_t>(pes_fn_141E532E0) / 6;
    Do(pes_fn_14063D2F0, Slot(kCourse), teams_, me_, side, Slot(kCopy), angle, course.reach, course.speed, course.loft, 1u, ticks,
       uint32_t(flag_), 0xFFFF00FFu);
    return Ask<int>(pes_fn_1421B7D40, Slot(kInit));
  }

  PesState& s_;
  const uint64_t teams_;
  const uint32_t me_;
  const uint8_t flag_;
  const uint64_t stack_, frame_;
  uint64_t analysis_ = 0, players_ = 0, ball_ = 0, field_ = 0, team_ = 0, body_ = 0, motion_ = 0;
  float facing_ = 0, speed_ = 0, my_z_ = 0, ball_z_ = 0, height_cm_ = 0;
  bool has_aim_ = false;
};

// (the match's teams, the man who clears, a byte PES hands its course test) -> degrees, -1 for no way
void ClearWay(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Keeper he(s, s.gpr[RCX], uint32_t(s.gpr[RDX]), uint8_t(s.gpr[R8]), entry - kFrame);
  s.gpr[RSP] = entry - kFrame;
  const float way = ClearanceWay(he);
  s.gpr[RSP] = entry;
  s.set_x_f32(0, way);
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(142108630, ClearWay)
