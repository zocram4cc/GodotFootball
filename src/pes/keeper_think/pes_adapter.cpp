// Between PES's match and think.hpp: the goalkeeper's think (0x142104C90).
#include <cmath>
#include <cstdint>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "think.hpp"

#define PES_FUNCTIONS(X)                                                                                                                     \
  X(140A48A10) X(140A48A30) X(140A48910) X(140A489F0) X(140A489D0) X(14124DAD0) X(140A57800) X(140A76240) X(141E532E0) X(141E532D0)          \
  X(140A3E190) X(140509E10) X(140590AE0) X(140A6E450) X(140A627E0) X(140A6CF70) X(140508600) X(140A6CBD0) X(142112A50) X(140509D30)          \
  X(14210AAD0) X(140509F10) X(142104C60) X(142115100) X(142114940) X(140A3AF90) X(140A3B510) X(14057D930) X(140587E20) X(140A6E340)          \
  X(140A71540) X(14043A020) X(14043A0A0) X(140A92D40) X(140458740) X(140477130) X(140439EF0) X(1404C8E60) X(140A6D400) X(140481B00)          \
  X(140A62EA0) X(140A62EE0) X(140A62D90) X(14044E020)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::keeper_think;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x178;  // PES's stack below its caller's: what it calls runs there
// What PES lends to its callees lies on its stack: two places from its stack pointer, and a byte in its caller's room, which they may change.
constexpr uint64_t kNumber = 0x60, kVector = 0x68, kButtonAbove = 0x10;

constexpr uint64_t kBrainAction = 0x08;
constexpr uint64_t kMotionFacing = 0x554, kFieldHalfLength = 0x00, kFieldBoxLine = 0x18;
constexpr uint8_t kNoButtonFrom = 0xF8;  // a button's byte: codes from this on are none
constexpr uint64_t kMotionMovesTo = 0x558, kMotionUnknown608 = 0x608;
constexpr uint64_t kClipMotion = 0x01, kClipFrame = 0x1A, kClipContact = 0x1C, kClipHolds = 0x145;
constexpr uint64_t kCardSkill = 0x16, kCardHeightCm = 0x31;
constexpr uint64_t kTeamSendsKeeper = 0xF2, kTeamDirection = 0x254, kTeamHappened = 0x6A4;
constexpr uint64_t kEventType = 0x00, kEventSide = 0x04, kEventFrame = 0x10, kEventKind = 0x1C, kEventBy = 0x38, kEventVector = 0x50;
constexpr uint64_t kAnalysisExpectsShot = 0x251FA, kAnalysisShot = 0x24840, kAnalysisTarget = 0x2482C, kAnalysisExpected = 0x2483C,
                   kAnalysisNearest = 0x2470C;
constexpr uint64_t kMatchPeriod = 0x1168, kMatchPlay = 0x116C, kMatchFrame = 0x1198, kMatchRestart = 0x1554, kMatchTaker = 0x173C;
constexpr uint64_t kFieldGoalHalfWidth = 0x08, kFieldBarHeight = 0x0C, kFieldBoxHalfWidth = 0x1C;
constexpr uint64_t kTurnKeeperOnGuard = 0x48;
// His record (what he keeps from think to think and gives his motions).
constexpr uint64_t kDiving = 0x12C8, kDiveTime = 0x12E4, kButtonsOwn = 0x1391, kButtonsOther = 0x1392, kHappened = 0x1394, kShotPlayed = 0x1398,
                   kReadyKept = 0x139B, kFromPlace = 0x139C, kFromPlaceNoted = 0x13A0, kReady = 0x13A1, kPressed = 0x13A2, kHeldX = 0x1414,
                   kHeldZ = 0x141C;
constexpr uint64_t kToldUnknown199B = 0x199B;
constexpr int kEventShot = 5, kEventPenaltyKind = 6, kShootOut = 9, kRestartsPlay = 3, kPenalty = 6, kFreeKick = 5, kGoesOn = 1, kStopped = 2;
constexpr int8_t kShootsMotion = 0x0A, kUnknownShotMotion = 0x36, kPreJumpMotion = 0x47;
constexpr int kAfterClearing = 0x81A1;  // OPEN what 0x140A62D90 answers

class Keeper {
 public:
  Keeper(PesState& s, uint64_t brain, uint64_t turn, uint64_t told, uint64_t record, uint64_t entry)
      : s_(s), brain_(brain), turn_(turn), told_(told), record_(record), entry_(entry), me_(At<uint32_t>(turn + 4)),
        side_(me_ >= uint32_t(kTeamSize) && me_ < uint32_t(kPlayers)), teams_(At<uint64_t>(turn + 0x38)) {}

  int Action() const { return At<int32_t>(brain_ + kBrainAction); }
  void Choose(int action) { At<int32_t>(brain_ + kBrainAction) = action; }

  bool IsTheBallInHisHalf() {
    motion_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), me_);
    ball_ = At<uint64_t>(Main() + kMainBall);
    const Vec3& ball = At<Vec3>(Ask<uint64_t>(pes_fn_140A57800, ball_));
    return (0 > Position().x) == (0 > ball.x);
  }

  void NoteHowFarHeIsFromWhereHeHeads() {
    if (MotionAction() != kKeeperBasePosition) return;
    At<float>(record_ + kFromPlace) = FromWhereHeHeadsNow();
    At<uint8_t>(record_ + kFromPlaceNoted) = 2;
  }

  void ForgetHisLastAnswer() {
    constexpr struct {
      uint16_t at, bytes;
    } kAnswer[] = {{0x1304, 8}, {0x130C, 4}, {0x1310, 2}, {0x1312, 1}, {0x1314, 4}, {0x1318, 2}, {0x131C, 4}, {0x1320, 2}, {0x1322, 1}, {0x1324, 4},
                   {0x1328, 2}, {0x132C, 8}, {0x1334, 4}, {0x1338, 1}, {0x133A, 2}, {0x133C, 8}, {0x1348, 8}, {0x1350, 4}, {0x1344, 1}, {0x1354, 2},
                   {0x1356, 1}, {0x1358, 8}, {0x1360, 1}, {0x1364, 8}, {0x136C, 4}, {0x1370, 2}, {0x1374, 8}, {0x137C, 1}, {0x1380, 8}, {0x1388, 1}};
    for (const auto& part : kAnswer) std::memset(reinterpret_cast<void*>(record_ + part.at), 0, part.bytes);
    At<uint16_t>(told_ + kToldUnknown199B) = 0;
  }

  void CountSinceSomethingHappened() {
    team_ = Ask<uint64_t>(pes_fn_140A48A30, Main(), side_);
    const uint32_t nth = me_ < uint32_t(kPlayers) ? me_ % kTeamSize : 0;
    happened_ = At<uint32_t>(team_ + kTeamHappened + 4 * nth);
    if (happened_ != 0) {
      At<uint32_t>(record_ + kHappened) = happened_ + Ask<uint32_t>(pes_fn_141E532E0) / 24;
      return;
    }
    int32_t& left = At<int32_t>(record_ + kHappened);
    if (left <= 0) return;
    --left;
    const uint32_t kind = At<uint32_t>(motion_ + kMotionUnknown608);
    if (kind == 4) At<uint8_t>(record_ + kButtonsOwn) = 1;
    else if (kind - 5 <= 1) At<uint8_t>(record_ + kButtonsOther) = 1;
  }

  void NoteAShotPlayed() {
    events_ = At<uint64_t>(teams_ + kTeamsBallEvents);
    event_ = Ask<uint64_t>(pes_fn_140A3E190, events_, 0);
    if (At<int32_t>(event_ + kEventType) != kEventShot) return;
    constexpr uint32_t kUnknownBits = 0x2A000;
    if (Ask<uint8_t>(pes_fn_140509E10, event_, ball_) != 1 && !(At<uint32_t>(event_ + kEventBy) & kUnknownBits) &&
        Ask<uint8_t>(pes_fn_140590AE0, teams_, me_) != 1)
      return;
    At<uint8_t>(record_ + kShotPlayed) = 1;
  }

  void LookWhoSteersHim() {
    const uint64_t match = At<uint64_t>(Main() + kMainMatch);
    penalty_ = At<int32_t>(match + kMatchPeriod) == kShootOut || At<int32_t>(event_ + kEventKind) == kEventPenaltyKind ||
               (At<int32_t>(match + kMatchPlay) == kRestartsPlay && At<int32_t>(match + kMatchRestart) == kPenalty);
    if (happened_ == 0 && At<int32_t>(event_ + kEventFrame) == At<int32_t>(match + kMatchFrame)) happened_ = 1;
    bool human = false;
    if (me_ < uint32_t(kPlayers)) {
      const Controller* pads = reinterpret_cast<const Controller*>(At<uint64_t>(Main() + 0x180));
      for (int i = 0; i < kControllers && !human; ++i) human = pads[i].player == me_;
    }
    At<uint8_t>(entry_ + kButtonAbove) = human && At<uint64_t>(turn_ + 0x28) != 0;
    analysis_ = At<uint64_t>(teams_ + kTeamsAnalysis);
    const int action = MotionAction();
    not_saving_ = action != kKeeperDeflects && action != kKeeperBlocks && action != kKeeperSnapUnder;
    const uint64_t card = Ask<uint64_t>(pes_fn_14124DAD0, Ask<uint64_t>(pes_fn_140A489F0, Main(), me_));
    skill_byte_ = At<uint8_t>(card + kCardSkill);
    const float rating = float(skill_byte_);
    skill_ = !(kPes.skill_from < rating) ? 0 : !(rating < kPes.skill_to) ? 1 : (rating - kPes.skill_from) / (kPes.skill_to - kPes.skill_from);
    margin_ = kPes.reach_margin_m - skill_ * kPes.reach_margin_by_skill_m;
  }

  bool IsSteeredByButton() const { return At<uint8_t>(entry_ + kButtonAbove) != 0; }
  bool TeamSendsHimOut() const { return At<uint8_t>(team_ + kTeamSendsKeeper) != 0; }
  bool LastEventIsAShot() const { return At<int32_t>(event_ + kEventKind) == kEventShot; }
  // Two buttons of his own (codes 0x3B and 0x0F) that leave the shot to him.
  bool PressesHisOwnButtons() const {
    const uint64_t button = At<uint64_t>(turn_ + 0x28);
    for (const uint8_t code : {uint8_t(0x3B), uint8_t(0x0F)})
      if (At<uint8_t>(button) < kNoButtonFrom && (At<uint8_t>(button) & 0x7F) == code) return true;
    return false;
  }
  bool IsReceiving() const { return MotionAction() == kPassGet; }
  bool IsReceivingHisSidesPass() {
    const uint64_t event = event_;
    if (At<uint32_t>(event + kEventSide) != side_) return false;
    const uint32_t type = uint32_t(At<int32_t>(event + kEventType));
    if (!(type - 1 <= 2 || type == 0x10)) return false;
    return Ask<uint32_t>(pes_fn_140A62EA0, teams_, At<uint64_t>(event + kEventBy)) == me_;
  }
  bool IsAPenaltyOrShootOut() const { return penalty_; }
  void PenaltyPart() {
    Do(pes_fn_142114940, brain_, turn_, told_, entry_ + kButtonAbove, record_);
    if (Action() == kKeeperSavingMove) PrepareTheDive();
  }

  // --- a shot on its way

  bool IsNotAlreadySaving() {
    clip_motion_ = At<int8_t>(Ask<uint64_t>(pes_fn_140A48910, Main(), me_) + kClipMotion);
    return not_saving_;
  }
  bool AnalysisExpectsAShot() const { return At<uint8_t>(analysis_ + kAnalysisExpectsShot + side_) != 0; }
  bool IsInAMotionThatForbidsIt() { return Ask<bool>(pes_fn_140A6E450, int(clip_motion_)); }
  bool SomebodyHasTheBall() {
    field_ = At<uint64_t>(Main() + kMainField);
    return Ask<uint32_t>(pes_fn_140A627E0, teams_, 0) <= uint32_t(kPlayers - 1);
  }
  uint32_t TicksSinceSomethingHappened() const { return happened_; }
  bool IsTheBallOnThePitch() {
    const Vec3& ball = At<Vec3>(Ask<uint64_t>(pes_fn_140A57800, ball_));
    return !(At<float>(field_ + kFieldHalfLength) < std::abs(ball.x));
  }
  bool WillTheBallLeaveByTheEnd(const Numbers& n) {
    return std::abs(At<Vec3>(Predicted(n.ticks_looked_ahead)).x) > At<float>(field_ + kFieldHalfLength);
  }
  bool IsInHisBox() const {
    return std::abs(Position().x) > At<float>(field_ + kFieldBoxLine) && std::abs(Position().z) < At<float>(field_ + kFieldBoxHalfWidth);
  }
  bool IsTheShotInDoubt() { return Ask<bool>(pes_fn_140508600, teams_, me_, uint32_t(0xFFFFFFFF)); }  // OPEN what it asks
  bool WasDeflectedWidely(const Numbers& n) {
    Do(pes_fn_140A6CBD0, event_ + kEventVector, Stack() + kVector);
    return std::abs(At<Vec3>(Stack() + kVector).x) > n.deflected_at_least_m;
  }

  // The tick at which the ball crosses the goal line, if it does before PES's own guess of when (a diver has a little longer).
  bool FollowTheBallToTheLine(const Numbers& n) {
    const uint64_t shot = analysis_ + kAnalysisShot + (side_ < 2 ? (side_ ^ 1) * 0x58 : 0);
    uint32_t last = uint32_t(int32_t(At<float>(shot + 4)));
    diving_ = MotionAction() == kKeeperSavingMove || At<uint8_t>(record_ + kDiving) != 0;
    if (diving_) last += Ask<uint32_t>(pes_fn_141E532E0) / 10;
    for (uint32_t tick = 1; tick <= last && tick <= uint32_t(n.ticks_looked_ahead); ++tick) {
      crossing_ = Predicted(tick);
      if (At<float>(field_ + kFieldHalfLength) <= std::abs(At<Vec3>(crossing_).x)) return true;
    }
    return false;
  }
  bool IsTheCrossingInTheGoal(const Numbers& n) const {
    const Vec3& at = At<Vec3>(crossing_);
    if (std::abs(at.z) > margin_ + At<float>(field_ + kFieldGoalHalfWidth)) return false;
    return !(std::abs(at.y) > At<float>(field_ + kFieldBarHeight) + n.above_the_bar_m + margin_ * n.above_the_bar_m);
  }

  float Skill() const { return float(skill_byte_); }
  bool IsAlreadyDiving() const { return MotionAction() == kKeeperSavingMove && diving_; }
  bool IsDivingOrJustDove() const { return diving_; }
  void PrepareTheDive() { Do(pes_fn_14210AAD0, turn_, told_, record_); }
  void Save() { Do(pes_fn_142112A50, brain_, turn_, told_, entry_ + kButtonAbove, record_); }
  bool HasAnAnswer() { return Ask<bool>(pes_fn_140509D30, turn_, brain_ + kBrainAction); }  // INF
  void EndTheDiveMark() { At<uint8_t>(record_ + kDiving) = 0; }
  void MarkTheDive() { At<uint8_t>(record_ + kDiving) = 1; }
  bool HasDiveTimeLeft() {
    constexpr float kPerSecond = 48;  // PES counts the dive's time in 48ths of a second
    return int32_t(Ask<float>(pes_fn_141E532D0) * At<float>(record_ + kDiveTime) / kPerSecond) > 0;
  }
  void SpendDiveTime() { Do(pes_fn_142104C60, record_ + kDiveTime); }
  bool IsItASave() { return Ask<bool>(pes_fn_140509F10, brain_ + kBrainAction); }  // INF
  bool IsPressingOut() const { return MotionAction() == kKeeperPress; }
  void ComeOutOrStay() { Do(pes_fn_142115100, brain_, turn_, told_, record_); }

  // --- what follows

  void EndTheDiveMarkOfTheShot() { At<uint8_t>(record_ + kDiving) = 0; }
  bool IsHeldByHisMotion() { return At<uint8_t>(Ask<uint64_t>(pes_fn_140A48910, Main(), me_) + kClipHolds) != 0; }

  void FindWhoWillShoot(const Numbers& n) {
    shooter_ = Ask<uint32_t>(pes_fn_140A627E0, teams_, 0);
    if (shooter_ > uint32_t(kPlayers - 1) && At<int32_t>(Ask<uint64_t>(pes_fn_140A3E190, events_, 0) + kEventType) != kEventShot) {
      const float dx = At<float>(analysis_ + kAnalysisTarget) - Position().x, dz = At<float>(analysis_ + kAnalysisTarget + 8) - Position().z;
      if (dz * dz + dx * dx > n.run_to_the_ball_from_m * n.run_to_the_ball_from_m) {
        const Vec3& heads = At<Vec3>(Ask<uint64_t>(pes_fn_140A76240, motion_));
        const float hx = At<float>(analysis_ + kAnalysisTarget) - heads.x, hz = At<float>(analysis_ + kAnalysisTarget + 8) - heads.z;
        if (hz * hz + hx * hx > n.heads_elsewhere_m * n.heads_elsewhere_m) {
          shooter_ = At<uint32_t>(analysis_ + kAnalysisExpected);
          if (shooter_ > uint32_t(kPlayers - 1)) shooter_ = At<uint32_t>(analysis_ + kAnalysisNearest + (side_ ? 0 : 0x58));
        }
      }
    }
    const uint64_t match = At<uint64_t>(Main() + kMainMatch);
    const uint64_t his_team = Ask<uint64_t>(pes_fn_140A489D0, Main(), side_);
    shooter_card_ = Ask<uint64_t>(pes_fn_140A3AF90, his_team, me_);
    if (At<int32_t>(match + kMatchRestart) == kFreeKick) shooter_ = At<uint32_t>(match + kMatchTaker);
  }
  bool MayLookAtHim() {
    At<int32_t>(Stack() + kNumber) = 0;
    return Ask<bool>(pes_fn_140A3B510, shooter_card_, Stack() + kNumber) && shooter_ <= uint32_t(kPlayers - 1);
  }

  void LookAtTheShooter(const Numbers& n) {
    his_clip_ = Ask<uint64_t>(pes_fn_140A48910, Main(), shooter_);
    his_motion_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), shooter_);
    his_side_ = shooter_ >= uint32_t(kTeamSize) && shooter_ < uint32_t(kPlayers);
    direction_ = At<uint8_t>(team_ + kTeamDirection);
    his_from_goal_ = Ask<float>(pes_fn_14057D930, analysis_, direction_, shooter_);
    my_from_goal_ = Ask<float>(pes_fn_14057D930, analysis_, direction_, me_);
    goal_bearing_ = Ask<float>(pes_fn_140587E20, analysis_, direction_, shooter_);
    const int8_t motion = At<int8_t>(his_clip_ + kClipMotion);
    const bool shoots = motion == kShootsMotion;
    const bool kicks = Ask<bool>(pes_fn_140A6E340, int(motion));
    shooting_ = At<int8_t>(his_clip_ + kClipMotion) == kUnknownShotMotion || kicks || shoots;
    goalward_ = Ask<float>(pes_fn_140A71540, analysis_, uint8_t(0 - direction_));
    At<float>(Stack() + kNumber) = goalward_;
    if (At<int8_t>(his_clip_ + kClipMotion) != kShootsMotion) {
      if (his_from_goal_ > n.shoots_from_within_m) shooting_ = false;
      constexpr float kBack = 180;
      if (Ask<float>(pes_fn_14043A020, goal_bearing_, his_motion_ + kMotionFacing) > n.aims_within_deg) shooting_ = false;
      if (std::abs(Ask<float>(pes_fn_14043A0A0, goal_bearing_, goalward_ + kBack)) > n.aims_within_deg) shooting_ = false;
    }
  }

  bool IsAboutToShootAtHisGoal(const Numbers& n) {
    bool near_enough = !(his_from_goal_ > n.far_shot_m && my_from_goal_ > n.and_he_beyond_m);
    if (std::abs(Position().x) > At<float>(At<uint64_t>(Main() + kMainField) + kFieldHalfLength)) near_enough = false;
    return side_ != his_side_ && shooting_ && near_enough;
  }

  bool IsTimedRightFor(const Numbers& n) {
    const uint32_t contact = At<uint16_t>(his_clip_ + kClipContact), frame = At<uint16_t>(his_clip_ + kClipFrame);
    const int soonest = int(double(Ask<float>(pes_fn_141E532D0)) / n.soonest_ticks_of_fps);
    const uint32_t fps = Ask<uint32_t>(pes_fn_141E532E0);
    int latest = int(fps * uint32_t(n.latest_ticks_per_48) / 48);
    latest -= int(Ask<uint32_t>(pes_fn_141E532E0) >> 3);
    constexpr float kOne = 1;
    latest -= int(Ask<float>(pes_fn_141E532D0) * (skill_ - kOne)) / 8;
    if (contact < frame) return false;
    ticks_ = contact - frame;
    return int(ticks_) >= soonest && int(ticks_) <= latest;
  }

  void LookAtTheBallAtHisTouch(const Numbers& n) {
    const Vec3 heads = At<Vec3>(Ask<uint64_t>(pes_fn_140A76240, motion_));
    At<Vec3>(Stack() + kVector) = heads;
    // (PES asks for the bearing he heads, how fast he goes and where he runs to, and uses none of the three.)
    if (heads.z != Position().z || heads.x != Position().x) Ask<float>(pes_fn_140A92D40, heads.x - Position().x, heads.z - Position().z);
    constexpr float kSlowest_mPerS = 0.6944444f;  // PES's float; 2.5f / 3.6f is one step higher
    Ask<float>(pes_fn_140458740, motion_, kSlowest_mPerS / Ask<float>(pes_fn_141E532D0));
    Ask<float>(pes_fn_140477130, motion_);
    ball_then_ = Predicted(ticks_);
    to_ball_ = Ask<float>(pes_fn_140439EF0, motion_ + kMotionPosition, ball_then_);
    from_heads_ = FromWhereHeHeadsNow();
    ball_reach_ = n.ball_reach_low_m;
    if (MotionAction() == kKeeperPress) ball_reach_ = n.ball_reach_pressing_m;
    else if (MotionAction() == kKeeperBasePosition && from_heads_ > n.away_from_his_place_m) ball_reach_ = n.ball_reach_away_from_place_m;
  }

  bool IsInAPlaceToSetHimself(const Numbers& n) {
    const uint64_t his = Ask<uint64_t>(pes_fn_14124DAD0, Ask<uint64_t>(pes_fn_140A489F0, Main(), shooter_));
    squared_to_ball_ = Ask<float>(pes_fn_1404C8E60, analysis_, me_);
    const float height = float(At<uint8_t>(his + kCardHeightCm)) / n.usual_height_cm;
    constexpr int kStrikingHeight = 10;
    if (!(Ask<float>(pes_fn_140A6D400, kStrikingHeight, height) > At<Vec3>(ball_then_).y)) return false;
    if (!(squared_to_ball_ > ball_reach_ * ball_reach_) || !(n.ball_farthest_m * n.ball_farthest_m > squared_to_ball_)) return false;
    if (!(n.faces_it_deg > Ask<float>(pes_fn_140481B00, motion_ + kMotionFacing, to_ball_))) return false;
    if (!(n.moves_with_it_deg > Ask<float>(pes_fn_140481B00, motion_ + kMotionMovesTo, to_ball_))) return false;
    return At<int8_t>(Ask<uint64_t>(pes_fn_140A48910, Main(), me_) + kClipMotion) != kPreJumpMotion;
  }

  // The cone round the shot's line in which he counts himself: the angle the goal takes seen from where the ball is meant to go, narrower the
  // more the shot goes across.
  float ConeOfTheShot(const Numbers& n) {
    const uint64_t field = At<uint64_t>(Main() + kMainField);
    constexpr float kBehind = 1;
    const float goal_x = (At<float>(field + kFieldHalfLength) + kBehind) * float(-int(int8_t(direction_)));
    const Vec3 ball = At<Vec3>(ball_then_);
    line_ = 0 != ball.z || goal_x != ball.x ? Bearing(goal_x - ball.x, 0 - ball.z) : 0;
    aim_ = Ask<float>(pes_fn_140439EF0, ball_then_, motion_ + kMotionPosition);  // from the ball to him
    const float x = At<float>(analysis_ + kAnalysisTarget), z = At<float>(analysis_ + kAnalysisTarget + 8);
    const float half = At<float>(field + kFieldGoalHalfWidth);
    const float one = half != z || goal_x != x ? Bearing(goal_x - x, half - z) : 0;
    const float other = -half != z || goal_x != x ? Bearing(goal_x - x, -half - z) : 0;
    const float goal = std::abs(Ask<float>(pes_fn_14043A0A0, one, other));
    const float across = std::abs(Ask<float>(pes_fn_14043A0A0, line_, goalward_));
    const float much = !(n.off_goalward_from_deg < across)  ? 0
                       : !(across < n.off_goalward_to_deg) ? 1
                                                           : (across - n.off_goalward_from_deg) / (n.off_goalward_to_deg - n.off_goalward_from_deg);
    const float cone = goal / (much * n.cone_divisor_more + n.cone_divisor);
    const float least = n.cone_least_deg > cone ? n.cone_least_deg : cone;
    cone_ = n.cone_most_deg < least ? n.cone_most_deg : least;
    return cone_;
  }
  float OffTheShotsLine() { return std::abs(Ask<float>(pes_fn_14043A0A0, aim_, line_)); }
  float SquaredToTheBall() const { return squared_to_ball_; }
  float FromWhereHeHeads() const { return from_heads_; }
  float OffTheLineToHisPlace() {
    const uint64_t heads = Ask<uint64_t>(pes_fn_140A76240, motion_);
    return std::abs(Ask<float>(pes_fn_14043A0A0, Ask<float>(pes_fn_140439EF0, ball_then_, heads), line_));
  }

  // --- the end of the think

  bool IsInPlay() const { return At<int32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchPlay) == kGoesOn; }
  bool IsBallStopped() const { return At<int32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchPlay) == kStopped; }
  bool StaysPressingOut() const {  // while the place noted for him is out in front of his box (INF)
    const uint64_t field = At<uint64_t>(Main() + kMainField);
    return !(At<float>(field + kFieldBoxLine) > std::abs(At<float>(record_ + kHeldX))) &&
           !(std::abs(At<float>(record_ + kHeldZ)) > At<float>(field + kFieldBoxHalfWidth));
  }
  bool IsReceivingPassNow() {
    const uint64_t event = Ask<uint64_t>(pes_fn_140A3E190, events_, 0);
    const uint32_t type = uint32_t(At<int32_t>(event + kEventType));
    if (!(type - 1 <= 2 || type == 0x10)) return false;
    const uint64_t by = At<uint64_t>(event + kEventBy);
    return Ask<uint32_t>(pes_fn_140A62EE0, teams_, uint32_t(by), uint32_t(by >> 32)) == me_;
  }
  void EndThePressMark() { At<uint8_t>(record_ + kPressed) = 0; }
  void MarkReady() {
    if (At<uint8_t>(record_ + kReadyKept) == 0) At<uint8_t>(record_ + kReady) = 1;
  }
  bool IsMarkedReady() const { return At<uint8_t>(record_ + kReady) != 0; }
  bool IsOutOfHisBox() {
    if (Ask<int>(pes_fn_140A62D90, teams_, me_, 0) != kAfterClearing) return false;
    const uint64_t field = At<uint64_t>(Main() + kMainField);
    return At<float>(field + kFieldBoxLine) > std::abs(Position().x) || std::abs(Position().z) > At<float>(field + kFieldBoxHalfWidth);
  }
  void MarkReadyAfterClearing() { At<uint8_t>(record_ + kReady) = 1; }
  bool IsTheBallLongInComing(const Numbers& n) {
    const float ticks = Ask<float>(pes_fn_14044E020, analysis_ + kAnalysisShot, me_);
    return ticks > Ask<float>(pes_fn_141E532D0) * n.ready_s;
  }
  void DropReady() { At<uint8_t>(record_ + kReady) = 0; }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  template <typename... Arguments>
  void Do(void (*function)(PesState&), Arguments... arguments) {
    CallFromPesFrame(s_, function, arguments...);
  }
  uint64_t Stack() const { return entry_ - kFrame; }
  const Vec3& Position() const { return At<Vec3>(motion_ + kMotionPosition); }
  int MotionAction() const { return At<int32_t>(motion_ + 0x5D0); }
  uint64_t Predicted(uint32_t tick) { return Ask<uint64_t>(pes_fn_140A6CF70, ball_, tick); }
  float FromWhereHeHeadsNow() {
    const Vec3& heads = At<Vec3>(Ask<uint64_t>(pes_fn_140A76240, motion_));
    const float x = Position().x - heads.x, z = Position().z - heads.z;
    return std::sqrt(z * z + x * x);
  }
  float Bearing(float x, float z) {
    constexpr float kTurn = 6.28318548f, kDegrees = 57.2957764f;
    float radians = Ask<float>(pes_fn_140A92D40, x, z);
    if (0 > radians) radians += kTurn;
    return radians * kDegrees;
  }

  PesState& s_;
  const uint64_t brain_, turn_, told_, record_, entry_;
  const uint32_t me_, side_;
  const uint64_t teams_;
  uint64_t motion_ = 0, ball_ = 0, team_ = 0, events_ = 0, event_ = 0, analysis_ = 0, field_ = 0, crossing_ = 0;
  uint64_t shooter_card_ = 0, his_clip_ = 0, his_motion_ = 0, ball_then_ = 0;
  uint32_t happened_ = 0, shooter_ = 0, his_side_ = 0, ticks_ = 0;
  uint8_t skill_byte_ = 0, direction_ = 0;
  int8_t clip_motion_ = 0;
  bool penalty_ = false, not_saving_ = false, diving_ = false, shooting_ = false;
  float skill_ = 0, margin_ = 0, his_from_goal_ = 0, my_from_goal_ = 0, goal_bearing_ = 0, goalward_ = 0, to_ball_ = 0, from_heads_ = 0,
        ball_reach_ = 0, squared_to_ball_ = 0, line_ = 0, aim_ = 0, cone_ = 0;
};

// (his brain, his turn, what he is told, his record) -> 1
void ThinkAsGoalkeeper(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Keeper he(s, s.gpr[RCX], s.gpr[RDX], s.gpr[R8], s.gpr[R9], entry);
  s.gpr[RSP] = entry - kFrame;
  Think(he);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = 1;
}

}  // namespace

PES_REPLACE_ANSWERS(142104C90, ThinkAsGoalkeeper, 1, {s.gpr[RCX], 0x10}, {s.gpr[R9] + kDiving, 0x180}, {s.gpr[R8] + kToldUnknown199B, 2})
