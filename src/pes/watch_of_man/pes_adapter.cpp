// Between PES's match and watch.hpp: 0x14063A490, (the watch, the think, what the caller says of the man).
#include <cmath>
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "watch.hpp"

#define PES_FUNCTIONS(X)                                                                                                    \
  X(140A48A30) X(140A489F0) X(140A48A10) X(140A48910) X(140A3E190) X(140A63F80) X(140A3E790) X(140A6CBD0) X(140A3E940)     \
  X(140A57650) X(14042D470) X(140A6C6D0) X(141E532D0) X(141E532E0) X(140A6E300) X(140A58320) X(140A6CF70) X(140A57800)     \
  X(140A8F890) X(140474C40) X(14124DAD0) X(140A6D0D0) X(140A6CF30) X(140A71260) X(140A714A0) X(14063DC10) X(140A3E5D0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::watch_of_man;
using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x178;
constexpr uint64_t kCone = 0x40, kPointAt = 0x78;  // from its stack pointer
constexpr uint64_t kOutAbove = 0x20;               // in its caller's room
constexpr uint64_t kTeamsEvents = 0xE0, kMatchFrame = 0x1198, kMatchPlay = 0x116C, kMatchRestart = 0x1554, kMatchRestartPlace = 0x155C,
                   kMatchOnPitch = 0x1748, kMainNumbers = 0x360, kBallState = 0x2920, kBallByte80 = 0x80, kBallByte4C = 0x4C,
                   kMotionAction = 0x5D0, kFacing = 0x554, kClipKind = 0x01, kClipFrame = 0x1A, kClipContact = 0x1C, kClipAngle = 0x11C,
                   kHeld = 0x1414, kHeldOther = 0x1420, kCardHeightCm = 0x31, kAnalysisTarget = 0x2482C, kTeamFlags = 0x4C00,
                   kTeamPlaces = 0x4B4C, kFieldAreaHalfWidth = 0x14, kFieldBoxLine = 0x18;

class Man {
 public:
  Man(PesState& s, uint64_t entry)
      : s_(s), entry_(entry), stack_(entry - kFrame), think_(s.gpr[RDX]), who_(At<Who>(s.gpr[R8])) {}

  const Who& who() const { return who_; }
  void Look() {
    events_ = At<uint64_t>(think_ + kTeamsEvents);
    match_ = At<uint64_t>(Main() + kMainMatch);
    analysis_ = At<uint64_t>(think_ + kTeamsAnalysis);
    field_ = At<uint64_t>(Main() + kMainField);
    ball_ = At<uint64_t>(Main() + kMainBall);
    team_ = Ask<uint64_t>(pes_fn_140A48A30, Main(), uint32_t(who_.side));
    record_ = Ask<uint64_t>(pes_fn_140A489F0, Main(), uint32_t(who_.player));
    motion_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), uint32_t(who_.player));
    clip_ = Ask<uint64_t>(pes_fn_140A48910, Main(), uint32_t(who_.player));
    first_ = Ask<uint64_t>(pes_fn_140A3E190, events_, 0);
  }

  bool HasTheBall() { return Ask<uint8_t>(pes_fn_140A63F80, think_, uint32_t(who_.player), 0) != 0; }
  int32_t CountOfRecords() { return Ask<int32_t>(pes_fn_140A3E790, events_, 0); }
  bool LastTouchIsLoose(float high, float wide) {
    const uint64_t event = Ask<uint64_t>(pes_fn_140A3E190, events_, 0);
    Ask<void>(pes_fn_140A6CBD0, event + 0x50, stack_ + kPointAt);
    Ask<void>(pes_fn_140A6CBD0, event + 0x56, stack_ + kCone);
    return At<float>(stack_ + kPointAt + 4) > high || !(std::abs(At<float>(stack_ + kCone + 4)) <= wide);
  }
  int32_t Frame() const { return At<int32_t>(match_ + kMatchFrame); }
  int32_t LastEventFrame(int32_t now, int32_t side) {
    constexpr int kNone = 55;
    int32_t frame = now;
    const uint64_t one = Ask<uint64_t>(pes_fn_140A3E940, events_, 37);
    if (At<int32_t>(one) != kNone && At<int32_t>(one + 0x14) == side) frame = At<int32_t>(one + 8);
    const uint64_t other = Ask<uint64_t>(pes_fn_140A3E940, events_, 12);
    if (At<int32_t>(other) != kNone && At<int32_t>(other + 0x14) == side && At<uint32_t>(other + 8) > At<uint32_t>(one + 8))
      frame = At<int32_t>(other + 8);
    return frame;
  }
  bool IsInPlay() const { return At<int32_t>(match_ + kMatchPlay) == 1; }
  int MotionAction() const { return At<int32_t>(motion_ + kMotionAction); }
  float BallPaceMeasure() { return Ask<float>(pes_fn_14042D470, Ask<float>(pes_fn_140A57650, ball_, 0)); }
  bool IsRestart() const { return At<int32_t>(match_ + kMatchPlay) == 3; }
  bool RestartAlreadyTaken() {
    if (uint32_t(At<int32_t>(match_ + kMatchRestart) - 2) > 1) return false;
    const uint64_t event = Ask<uint64_t>(pes_fn_140A3E940, events_, 0);
    return At<uint8_t>(first_ + 0x2D) != 0 && At<int32_t>(event) != 55 && At<int32_t>(event + 0x14) == 3 &&
           !(At<uint32_t>(first_ + 0x10) < At<uint32_t>(event + 8));
  }

  float UnknownNumberOfTheMatch() const { return At<float>(At<uint64_t>(Main() + kMainNumbers) + 8); }
  Vec3 Place() const { return At<Vec3>(motion_ + kMotionPosition); }
  Vec3 Velocity() { return At<Vec3>(Ask<uint64_t>(pes_fn_140A6C6D0, motion_, stack_ + kCone, 0.0f)); }
  float Facing() const { return At<float>(motion_ + kFacing); }
  float HalfLength() const { return At<float>(field_); }
  float BoxLine() const { return At<float>(field_ + kFieldBoxLine); }
  float AreaHalfWidth() const { return At<float>(field_ + kFieldAreaHalfWidth); }
  Vec3 AnalysisTarget() const { return At<Vec3>(analysis_ + kAnalysisTarget); }
  float TicksPerSecondAsNumber() { return Ask<float>(pes_fn_141E532D0); }

  void TargetFromTheRestart(Vec3& target) { target = At<Vec3>(match_ + kMatchRestartPlace); }
  int BallState() const { return At<int32_t>(ball_ + kBallState); }
  int ClipKind() const { return At<uint8_t>(clip_ + kClipKind); }
  int32_t ContactFrame() const { return At<uint16_t>(clip_ + kClipContact); }
  int32_t ClipFrame() const { return At<uint16_t>(clip_ + kClipFrame); }
  Vec3 BallAt(uint32_t tick) { return At<Vec3>(Ask<uint64_t>(pes_fn_140A6CF70, ball_, tick)); }
  Vec3 BallNow() { return At<Vec3>(Ask<uint64_t>(pes_fn_140A57800, ball_)); }
  void TargetHeld(Vec3& target, bool by_his_record) {
    uint64_t from = record_ + kHeld;
    if (by_his_record && Ask<int32_t>(pes_fn_140A58320, record_) != 4) from = record_ + kHeldOther;
    target = At<Vec3>(from);
  }
  bool UnknownOfTheClip() { return Ask<uint8_t>(pes_fn_140A6E300, uint32_t(int32_t(At<int8_t>(clip_ + kClipKind)))) != 0; }
  int32_t LastEventType() { return At<int32_t>(Ask<uint64_t>(pes_fn_140A3E190, events_, 0)); }

  // Without the ball he is taken to head for where it is going, if that is more than a metre off.
  void TurnTheHeading(Watch& watch) {
    const uint64_t place = reinterpret_cast<uint64_t>(&watch.place), target = reinterpret_cast<uint64_t>(&watch.target);
    const float to_target = Ask<float>(pes_fn_140A8F890, place, target);
    const float to_ball = Ask<float>(pes_fn_140A8F890, target, Ask<uint64_t>(pes_fn_140A57800, At<uint64_t>(Main() + kMainBall)));
    uint64_t from = place, to = target;
    if (!(to_target > 1.0f)) {
      if (!(to_ball > 1.0f)) return;
      to = Ask<uint64_t>(pes_fn_140A57800, At<uint64_t>(Main() + kMainBall));
      from = target;
    }
    const float heading = At<float>(Ask<uint64_t>(pes_fn_140474C40, from, entry_ + kOutAbove, to));
    watch.heading = heading;
    if (0 > heading) watch.heading = heading + 360;
    else if (!(heading < 360)) watch.heading = heading - 360;
  }

  int HeightCm() { return At<uint8_t>(Ask<uint64_t>(pes_fn_14124DAD0, record_) + kCardHeightCm); }
  uint8_t BallByte80() const { return At<uint8_t>(ball_ + kBallByte80); }
  uint8_t BallByte4C() const { return At<uint8_t>(ball_ + kBallByte4C); }
  bool UnknownOfTheBall() { return Ask<uint8_t>(pes_fn_140A6D0D0, ball_) != 0; }
  bool BallGoesFartherThanTheTarget(const Vec3& target) {
    const uint64_t there = Ask<uint64_t>(pes_fn_140A6CF30, ball_, 0);
    const float one = Ask<float>(pes_fn_140A8F890, Ask<uint64_t>(pes_fn_140A57800, ball_), there);
    const float other = Ask<float>(pes_fn_140A8F890, Ask<uint64_t>(pes_fn_140A57800, ball_), reinterpret_cast<uint64_t>(&target));
    return other > one;
  }

  float BearingOfTheirs() {
    const uint64_t bearings = Ask<uint64_t>(pes_fn_140A71260, analysis_, uint32_t(int32_t(who_.direction)));
    return At<float>(bearings + int64_t(who_.player) * 4);
  }
  float SquaredOfTheirs() {
    const uint64_t table = Ask<uint64_t>(pes_fn_140A714A0, analysis_, uint32_t(int32_t(who_.direction)));
    const int32_t me = who_.player;
    if (uint32_t(me) > 21) return 0;
    const int first = me >= 11 ? 11 : 0;
    return At<float>(table + (At<uint8_t>(table + me + 0xB2) + first) * uint64_t(8) + 4);
  }
  // 0x14063DC10 on a cone: from a point, its bearing, how far, how wide, and a number (OPEN).
  bool NobodyCone(const Vec3& from, float bearing, float far, float wide, float number) {
    At<Vec3>(stack_ + kCone) = from;
    At<float>(stack_ + kCone + 0x0C) = bearing;
    At<float>(stack_ + kCone + 0x10) = far;
    At<float>(stack_ + kCone + 0x14) = wide;
    At<float>(stack_ + kCone + 0x18) = number;
    const uint32_t third = uint32_t(Ask<int32_t>(pes_fn_141E532E0)) / 3;
    return Ask<uint8_t>(pes_fn_14063DC10, think_, uint32_t(who_.player), stack_ + kCone, 0, third, 0, uint32_t(-1)) != 0;
  }

  bool IsOnThePitch(uint32_t player) const { return At<uint8_t>(match_ + player + kMatchOnPitch) != 0; }
  uint32_t Flag(int nth) const { return At<uint32_t>(team_ + kTeamFlags + 4 * uint64_t(nth)); }
  float PlaceOfNumber(int nth) const { return At<float>(team_ + kTeamPlaces + 12 * uint64_t(nth)); }
  float XOf(uint32_t player) { return At<Vec3>(Ask<uint64_t>(pes_fn_140A48A10, Main(), player) + kMotionPosition).x; }

  bool EventSevenIsThere() { return At<int32_t>(Ask<uint64_t>(pes_fn_140A3E5D0, events_, 7, 0)) != 55; }
  float ClipAngle() const { return At<float>(clip_ + kClipAngle); }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }

  PesState& s_;
  const uint64_t entry_, stack_, think_;
  const Who& who_;
  uint64_t events_ = 0, match_ = 0, analysis_ = 0, field_ = 0, ball_ = 0, team_ = 0, record_ = 0, motion_ = 0, clip_ = 0, first_ = 0;
};

void RenewTheWatch(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Watch& watch = At<Watch>(s.gpr[RCX]);
  Man he(s, entry);
  s.gpr[RSP] = entry - kFrame;
  Renew(he, watch);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(14063A490, RenewTheWatch, {s.gpr[RCX], sizeof(pes::watch_of_man::Watch)})
