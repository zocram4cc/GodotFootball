// Between PES's match and dive.hpp: the goalkeeper's preparation of his dive (0x14210AAD0) and his plan for a ball that gets round him
// (0x14210B890), and his save (0x14210BE70). What they lend to PES's functions lies on PES's stack, where PES's has it.
#include <cmath>
#include <cstdint>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "dive.hpp"
#include "save.hpp"

#define PES_FUNCTIONS(X)                                                                                                            \
  X(140A48A10) X(140A48A30) X(140A48910) X(140A71540) X(140A71240) X(140A57800) X(140A57450) X(140A3E190) X(140509E10)             \
  X(14124DAD0) X(140A627E0) X(140A75BE0) X(14046F230) X(140A76240) X(140439EF0) X(14043A0A0) X(141E532D0) X(141E532E0)             \
  X(140508600) X(1405082D0) X(140A6CF70) X(140A6D400) X(140A92D40) X(140477130) X(1406B9270) X(140A8F7C0) X(140508280)             \
  X(14058C910) X(14210B890) X(14210BE70)             \
  X(140A756F0) X(140A4F720) X(140A489F0) X(1404AB8E0) X(14058BD90) X(14058E700) X(14210D200) X(14058BCF0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::keeper_dive;
using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kTurnPlayer = 0x04, kTurnTeams = 0x38, kTurnMotions = 0x40;
constexpr uint64_t kRecordPlan = 0x12C8, kRecordNotedFor = 0x1438, kRecordNotedPoint = 0x143C;
constexpr uint64_t kMotionFacingAt = 0x574, kMotionAction = 0x5D0;
constexpr uint64_t kTeamDirection = 0x254, kEventFrame = 0x10, kCardHeightCm = 0x31, kClipKind = 0x01;
constexpr uint64_t kAnalysisFromTheBall = 0x247D4;
constexpr uint64_t kAnalysisNearestOfSide = 0x24840, kAnalysisShotTicks = 0x24844, kAnalysisShotPlace = 0x248F2, kNearestBytes = 8;
constexpr uint64_t kRecordHeld = 0x1414;
constexpr uint64_t kFieldHalfLength = 0x00, kFieldGoalHalfWidth = 0x08, kFieldBarHeight = 0x0C, kFieldGoalAreaHalfAcross = 0x14,  // INF: 0x14
                   kFieldBoxLine = 0x18;
constexpr int kSavingMove = 77, kPreJump = 71;

class Match {
 protected:
  Match(PesState& s) : s_(s), entry_(s.gpr[RSP]) {}

  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  uint64_t Ball() const { return At<uint64_t>(Main() + kMainBall); }
  // Ticks until he is at a point (0x1406B9270 answers seconds; 0 when it says no).
  uint32_t TicksTo(uint64_t turn, uint64_t seconds, uint64_t byte, int kind, uint64_t point, int one, int other) {
    if (Ask<uint8_t>(pes_fn_1406B9270, At<uint64_t>(turn + kTurnMotions), seconds, byte, kind, point, one, other, 2, 0) == 0) return 0;
    const float ticks = TicksPerSecondAsNumber() * At<float>(seconds);
    const int32_t whole = int32_t(ticks);
    return whole < 0 ? 1 : uint32_t(whole);
  }

  PesState& s_;
  const uint64_t entry_;
  uint64_t ball_ = 0, field_ = 0, last_ball_ = 0;
  float post_ = 0;

 public:
  int32_t TicksPerSecond() { return Ask<int32_t>(pes_fn_141E532E0); }
  uint32_t AnUnknownAnswer() { return Ask<uint8_t>(pes_fn_140508280); }  // OPEN
  const Vec3& BallAt(uint32_t tick) {
    last_ball_ = Ask<uint64_t>(pes_fn_140A6CF70, ball_ ? ball_ : Ball(), tick);
    return At<Vec3>(last_ball_);
  }
  const Vec3& LastBallAt() const { return At<Vec3>(last_ball_); }
  bool GoesOut() {
    ball_ = Ball();
    field_ = At<uint64_t>(Main() + kMainField);
    post_ = At<float>(field_ + kFieldGoalHalfWidth);
    const Vec3& far = BallAt(kLookAhead - 1);
    return std::abs(far.x) > At<float>(field_ + kFieldHalfLength);
  }
  bool IsOverTheLine(uint32_t tick, const Numbers& n) {
    const Vec3& ball = BallAt(tick);
    const float margin = post_ - std::abs(ball.z) > n.post_near_m ? 0 : n.over_the_line_m;
    return std::abs(ball.x) > At<float>(field_ + kFieldHalfLength) - margin;
  }
  float TicksPerSecondAsNumber() { return Ask<float>(pes_fn_141E532D0); }

 protected:
  float Bearing(float x, float z) {
    constexpr float kTurn = 6.28318548f, kDegrees = 57.2957764f;
    float radians = Ask<float>(pes_fn_140A92D40, x, z);
    if (0 > radians) radians += kTurn;
    return radians * kDegrees;
  }
};

// --- 0x14210AAD0

class Preparing : public Match {
 public:
  static constexpr uint64_t kFrame = 0x1D8, kPlanAt = 0x180, kPointAt = 0x190, kVelocityAt = 0xF8, kFacingAt = 0x128;
  static constexpr uint64_t kTakeCopyAt = 0x138;  // the second copy of the point, lent by the last of the three calls for a save

  Preparing(PesState& s)
      : Match(s), turn_(s.gpr[RCX]), told_(s.gpr[RDX]), record_(s.gpr[R8]), me_(At<uint32_t>(turn_ + kTurnPlayer)),
        teams_(At<uint64_t>(turn_ + kTurnTeams)) {
    std::memcpy(&plan(), reinterpret_cast<const void*>(record_ + kRecordPlan), sizeof(Plan));
  }

  Plan& plan() { return At<Plan>(entry_ - kPlanAt); }

  void Look() {
    motion_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), me_);
    const uint32_t side = int32_t(me_) >= kTeamSize && int32_t(me_) < kPlayers;
    field_ = At<uint64_t>(Main() + kMainField);
    const uint8_t direction = At<uint8_t>(Ask<uint64_t>(pes_fn_140A48A30, Main(), side) + kTeamDirection);
    analysis_ = At<uint64_t>(teams_ + kTeamsAnalysis);
    attack_ = Ask<float>(pes_fn_140A71540, analysis_, direction);
    goalward_ = Within360(Within360(Ask<float>(pes_fn_140A71240, analysis_, direction)) + 180);
    ball_ = Ball();
    now_ = Ask<uint64_t>(pes_fn_140A57800, ball_);
    Ask<void>(pes_fn_140A57450, ball_, entry_ - kVelocityAt, 0);
    event_ = Ask<uint64_t>(pes_fn_140A3E190, At<uint64_t>(teams_ + kTeamsBallEvents), 0);
    event_is_new_ = Ask<uint8_t>(pes_fn_140509E10, event_, ball_) != 0;
    const uint64_t card = Ask<uint64_t>(pes_fn_14124DAD0, record_);
    noted_ = At<Vec3>(record_ + kRecordNotedPoint);
    goal_x_ = float(-int(int8_t(direction))) * At<float>(field_ + kFieldHalfLength);
    height_ratio_ = float(At<uint8_t>(card + kCardHeightCm)) * kPes.metres_per_cm / kPes.usual_height_m;
  }

  bool IsInHisSavingMove() const { return At<int32_t>(motion_ + kMotionAction) == kSavingMove; }
  void ForgetThePlan() {
    const uint8_t padding[3] = {plan().unknown_01[0], plan().unknown_01[1], plan().unknown_01[2]};
    plan() = Plan{};
    std::memcpy(plan().unknown_01, padding, sizeof(padding));
  }
  bool EventIsNew() const { return event_is_new_; }
  int32_t EventFrame() const { return At<int32_t>(event_ + kEventFrame); }
  uint32_t AskWhoHasTheBall() { return Ask<uint32_t>(pes_fn_140A627E0, teams_, 0); }
  int MotionPace() { return Ask<int32_t>(pes_fn_140A75BE0, motion_); }

  float HeadsOffHisFacing() {
    const float facing = At<float>(Ask<uint64_t>(pes_fn_14046F230, motion_ + kMotionFacingAt, entry_ - kFacingAt));
    const uint64_t heads = Ask<uint64_t>(pes_fn_140A76240, motion_);
    const float bearing = Ask<float>(pes_fn_140439EF0, motion_ + kMotionPosition, heads);
    return std::abs(Ask<float>(pes_fn_14043A0A0, bearing, facing));
  }

  bool NotedPointIsFresh() {
    const float for_ticks = float(At<int32_t>(record_ + kRecordNotedFor));
    return for_ticks > TicksPerSecondAsNumber();
  }
  bool NotedPointIsFartherThanHim() const {
    const float x = goal_x_ - noted_.x, z = 0 - noted_.z, his_x = goal_x_ - Position().x, his_z = 0 - Position().z;
    return z * z + x * x > his_z * his_z + his_x * his_x;
  }
  bool MayKeepTheNotedPoint() {
    if (Ask<uint8_t>(pes_fn_140508600, teams_, me_, uint32_t(-1)) != 0) return false;
    return Ask<uint8_t>(pes_fn_1405082D0, turn_) != 0;
  }
  const Vec3& NotedPoint() const { return noted_; }

  bool IsInHisPreJump() { return At<uint8_t>(Ask<uint64_t>(pes_fn_140A48910, Main(), me_) + kClipKind) == kPreJump; }
  float BoxLine() const { return At<float>(field_ + kFieldBoxLine); }
  float HalfLength() const { return At<float>(field_ + kFieldHalfLength); }
  float GoalAreaHalfAcross() const { return At<float>(field_ + kFieldGoalAreaHalfAcross); }
  float BarHeight() const { return At<float>(field_ + kFieldBarHeight); }

  Vec3 BallNow() const { return At<Vec3>(now_); }
  const Vec3& BallVelocity() const { return At<Vec3>(entry_ - kVelocityAt); }
  float HeightRatio() const { return height_ratio_; }
  float AttackHeading() const { return attack_; }
  float Goalward() const { return goalward_; }
  float Reach(int which, float ratio) { return Ask<float>(pes_fn_140A6D400, which, ratio); }

  float SquaredFromHim(const Vec3& point) const {
    const float x = Position().x - point.x, z = Position().z - point.z;
    return z * z + x * x;
  }
  float BearingFromHim(const Vec3& point) {
    const Vec3& his = Position();
    if (point.z == his.z && point.x == his.x) return 0;
    return Within360(Bearing(point.x - his.x, point.z - his.z));
  }
  float BallComesFromBehind(uint32_t tick) {  // degrees between the ball's way to him and its way on
    const uint64_t ball_then = Ask<uint64_t>(pes_fn_140A6CF70, ball_, tick);
    const float bearing = Ask<float>(pes_fn_140439EF0, motion_ + kMotionPosition, ball_then);
    const float from_ball = At<float>(analysis_ + kAnalysisFromTheBall + int64_t(int32_t(me_)) * 4);
    return std::abs(Ask<float>(pes_fn_14043A0A0, Within360(from_ball + 180), bearing));
  }
  float UnknownClipMeasure() { return Ask<float>(pes_fn_140477130, motion_); }  // OPEN
  float HeadsOffThePlan(const Vec3& where) {
    const Vec3& heads = At<Vec3>(Ask<uint64_t>(pes_fn_140A76240, motion_));
    const Vec3& his = Position();
    const float to_heads = heads.z == his.z && heads.x == his.x ? 0 : Bearing(heads.x - his.x, heads.z - his.z);
    const float to_where = where.z == his.z && where.x == his.x ? 0 : Bearing(where.x - his.x, where.z - his.z);
    return std::abs(Ask<float>(pes_fn_14043A0A0, to_heads, to_where));
  }

  void PlanTheSave(Plan& plan, const Vec3& take, uint32_t tick, uint32_t rest, float ratio, bool from_second_copy) {
    const uint64_t point = entry_ - (from_second_copy ? kTakeCopyAt : kPointAt);
    At<Vec3>(point) = take;
    Ask<void>(pes_fn_14210BE70, Address(plan), record_, turn_, told_, point, tick, rest, ratio);
  }
  void PlanRoundHim(Plan& plan, const Vec3& point, uint32_t tick, uint32_t rest) {
    At<Vec3>(entry_ - kPointAt) = point;
    Ask<void>(pes_fn_14210B890, Address(plan), turn_, told_, entry_ - kPointAt, tick, rest);
  }

  void Keep() {
    const uint8_t* from = reinterpret_cast<const uint8_t*>(&plan());
    At<uint8_t>(record_ + kRecordPlan) = from[0];
    constexpr size_t kAfterPadding = offsetof(Plan, ball_at);
    std::memcpy(reinterpret_cast<void*>(record_ + kRecordPlan + kAfterPadding), from + kAfterPadding, sizeof(Plan) - kAfterPadding);
  }

 private:
  static uint64_t Address(Plan& plan) { return reinterpret_cast<uint64_t>(&plan); }
  const Vec3& Position() const { return At<Vec3>(motion_ + kMotionPosition); }

  const uint64_t turn_, told_, record_;
  const uint32_t me_;
  const uint64_t teams_;
  uint64_t motion_ = 0, analysis_ = 0, now_ = 0, event_ = 0;
  Vec3 noted_;
  float attack_ = 0, goalward_ = 0, goal_x_ = 0, height_ratio_ = 0;
  bool event_is_new_ = false;
};

// (his turn, what he is told, his record)
void PrepareHisDive(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Preparing he(s);
  s.gpr[RSP] = entry - Preparing::kFrame;
  PrepareTheDive(he);
  he.Keep();
  s.gpr[RSP] = entry;
}

// --- 0x14210B890

// Where PES keeps what it lends, from its stack pointer at entry: its own room below, and the caller's slots above.
class RoundHim : public Match {
 public:
  static constexpr uint64_t kFrame = 0x128, kPointBelow = 0xA8, kPushBelow = 0xB8, kKindBelow = 0xC8;
  static constexpr uint64_t kWaitAbove = 0x08, kTicksAbove = 0x10, kCrossAbove = 0x20, kByteOne = 0x28, kByteTwo = 0x30;

  RoundHim(PesState& s) : Match(s), turn_(s.gpr[RDX]) {}

  Vec3& Point() { return At<Vec3>(entry_ - kPointBelow); }

  uint32_t TicksToReach(int kind, bool first) {
    const uint64_t seconds = entry_ + (first ? kTicksAbove : kByteOne), byte = entry_ + (first ? kWaitAbove : kByteTwo);
    At<float>(seconds) = 0;
    At<uint8_t>(byte) = 0;
    if (!first) At<int32_t>(entry_ - kKindBelow) = kind;
    At<Vec3>(entry_ - kPushBelow) = Point();
    return TicksTo(turn_, seconds, byte, kind, entry_ - kPushBelow, 1, first ? 1 : 0);
  }

  void FindThePush(float metres_an_hour, float seconds_an_hour) {
    const uint64_t motion = Ask<uint64_t>(pes_fn_140A48A10, Main(), At<uint32_t>(turn_ + kTurnPlayer));
    At<int32_t>(entry_ + kWaitAbove) = 0;
    At<Vec3>(entry_ - kPushBelow) = Vec3{};
    const Vec3 point = Point(), &his = At<Vec3>(motion + kMotionPosition);
    angle_ = point.z == his.z && point.x == his.x ? 0 : Bearing(point.x - his.x, point.z - his.z);
    const float speed = metres_an_hour / (TicksPerSecondAsNumber() * seconds_an_hour);
    At<float>(entry_ + kTicksAbove) = Within360(angle_);
    Ask<void>(pes_fn_140A8F7C0, entry_ - kPushBelow, entry_ + kTicksAbove, speed);
  }

  uint32_t& CrossingTick() { return At<uint32_t>(entry_ + kCrossAbove); }

  bool FindsATake(uint32_t ticks) {
    constexpr int kFour = 4;
    At<uint8_t>(entry_ + kByteOne) = 0;
    At<uint8_t>(entry_ + kByteTwo) = 0;
    At<uint32_t>(entry_ + kTicksAbove) = ticks;
    At<int32_t>(entry_ - kKindBelow) = kFour;
    return Ask<uint8_t>(pes_fn_14058C910, entry_ + kWaitAbove, entry_ + kByteOne, entry_ + kByteTwo, entry_ + kCrossAbove, entry_ + kTicksAbove,
                        entry_ - kPointBelow, entry_ - kPushBelow, angle_, entry_ - kKindBelow, turn_, 0) != 0;
  }
  int32_t WaitTicks() const { return At<int32_t>(entry_ + kWaitAbove); }

 private:
  const uint64_t turn_;
  float angle_ = 0;
};

// (the plan, his turn, -, the point, the tick, what he still needs of his jump)
void PlanRoundHim(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Plan& plan = At<Plan>(s.gpr[RCX]);
  const Vec3 point = At<Vec3>(s.gpr[R9]);
  const uint32_t tick = At<uint32_t>(entry + 0x28), rest = At<uint32_t>(entry + 0x30);
  RoundHim he(s);
  s.gpr[RSP] = entry - RoundHim::kFrame;
  PlanForABallGettingRoundHim(he, plan, point, tick, rest);
  s.gpr[RSP] = entry;
}

// --- 0x14210BE70

class Saving : public Match {
 public:
  static constexpr uint64_t kFrame = 0x1E8;
  // Below its stack pointer at entry.
  static constexpr uint64_t kSeconds = 0x178, kPoint = 0x170, kByte = 0x160, kWait = 0x15C, kKind = 0x158, kTicks = 0x150, kFlagTwo = 0x148,
                            kFlagOne = 0x147, kCrossTwo = 0x144, kSecondWait = 0x140, kSecondPoint = 0x128, kFirstPoint = 0x118,
                            kOffset = 0x108, kLinePoint = 0xF8;
  // Above it: the caller's slots.
  static constexpr uint64_t kGivenUp = 0x08, kRecord = 0x10, kTurn = 0x18, kTold = 0x20, kCross = 0x28, kTickSlot = 0x30;

  Saving(PesState& s)
      : Match(s), record_(s.gpr[RDX]), turn_(s.gpr[R8]), told_(s.gpr[R9]), asked_(At<uint64_t>(entry_ + kCross)),
        me_(At<uint32_t>(turn_ + kTurnPlayer)), plan_(s.gpr[RCX]) {
    At<uint64_t>(entry_ + kRecord) = record_;
    At<uint64_t>(entry_ + kTurn) = turn_;
    At<uint64_t>(entry_ + kTold) = told_;
  }

  Vec3& Point() { return At<Vec3>(entry_ - kPoint); }
  const Vec3& AskedPoint() const { return At<Vec3>(asked_); }
  int32_t& ReachKind() { return At<int32_t>(entry_ - kKind); }

  uint32_t TicksToReachAskedPoint() {
    At<Vec3>(entry_ - kFirstPoint) = AskedPoint();
    At<uint8_t>(entry_ + kCross) = 0;
    At<float>(entry_ - kSeconds) = 0;
    return TicksTo(turn_, entry_ - kSeconds, entry_ + kCross, ReachKind(), entry_ - kFirstPoint, 1, 1);
  }
  float LookAtThePoint() {  // and how far it is from him
    motion_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), At<uint32_t>(turn_ + kTurnPlayer));
    const float x = Position().x - Point().x, z = Position().z - Point().z;
    return std::sqrt(z * z + x * x);
  }
  float BearingOfThePoint() {
    const Vec3& his = Position();
    return Point().z == his.z && Point().x == his.x ? 0 : Bearing(Point().x - his.x, Point().z - his.z);
  }

  float Pace(int way) { return Ask<float>(pes_fn_140A756F0, way, ReachKind()); }
  void TakeHisOwnPlace() { Point() = Position(); }
  void Move(float bearing, float metres) {
    At<float>(entry_ - kSeconds) = bearing;
    Ask<void>(pes_fn_140A8F7C0, entry_ - kPoint, entry_ - kSeconds, metres);
  }
  uint32_t TicksToReachWhereHeMoved() {
    At<Vec3>(entry_ - kSecondPoint) = Point();
    At<float>(entry_ - kSeconds) = 0;
    At<uint8_t>(entry_ - kByte) = 0;
    return TicksTo(turn_, entry_ - kSeconds, entry_ - kByte, ReachKind(), entry_ - kSecondPoint, 0, 1);
  }

  void TakeTheBallAt(uint32_t tick) { Point() = BallAt(tick); }
  uint32_t TicksFromWhereHeStands() {
    held_ = Ask<uint64_t>(pes_fn_140A489F0, Main(), At<uint32_t>(turn_ + kTurnPlayer)) + kRecordHeld;
    At<Vec3>(entry_ - kFirstPoint) = Point();
    At<float>(entry_ + kTurn) = 0;
    At<uint8_t>(entry_ + kTickSlot) = 0;
    return TicksTo(turn_, entry_ + kTurn, entry_ + kTickSlot, ReachKind(), entry_ - kFirstPoint, 0, 1);
  }
  void HoldHisHeldPointIfNearer(uint32_t to_there, uint32_t cross) {
    const Vec3& held = At<Vec3>(held_);
    if (std::abs(Point().x) > std::abs(held.x) && to_there < cross) Point() = held;
  }
  float TicksToTheShot() {  // what the analysis has for him among the men nearest the shot
    const int32_t me = int32_t(At<uint32_t>(turn_ + kTurnPlayer));
    const uint64_t analysis = At<uint64_t>(At<uint64_t>(turn_ + kTurnTeams) + kTeamsAnalysis);
    if (uint32_t(me) > uint32_t(kPlayers - 1)) return 0;
    const int64_t first = me >= kTeamSize ? kTeamSize : 0;
    return At<float>(analysis + kAnalysisShotTicks + (At<uint8_t>(analysis + me + kAnalysisShotPlace) + first) * kNearestBytes);
  }

  uint32_t TicksOfTheNearestOpponent() {
    At<uint8_t>(entry_ + kCross) = 1;
    const int64_t other = (int32_t(me_) >= kTeamSize && int32_t(me_) < kPlayers) ^ 1;
    const uint64_t analysis = At<uint64_t>(At<uint64_t>(turn_ + kTurnTeams) + kTeamsAnalysis);
    return uint32_t(int64_t(At<float>(analysis + kAnalysisNearestOfSide + other * kTeamSize * kNearestBytes + 4)));
  }
  bool AnOpponentIsNear() {
    const uint32_t other = (int32_t(me_) >= kTeamSize && int32_t(me_) < kPlayers) ^ 1;
    return Ask<uint8_t>(pes_fn_140A4F720, At<uint64_t>(turn_ + kTurnTeams), entry_ - kPoint, other, kPes.opponent_near_m, 0, 0) != 0;
  }
  float Reach(int which, float ratio) { return Ask<float>(pes_fn_140A6D400, which, ratio); }
  uint32_t TicksToReach(const Vec3& ball) {
    At<Vec3>(entry_ - kLinePoint) = ball;
    At<float>(entry_ - kSeconds) = 0;
    At<uint8_t>(entry_ - kByte) = 0;
    return TicksTo(turn_, entry_ - kSeconds, entry_ - kByte, ReachKind(), entry_ - kLinePoint, 1, 1);
  }
  void TakeTheBallIfLowEnough(uint32_t tick, int which, float ratio, float spare) {
    const Vec3& ball = BallAt(tick);
    if (Reach(which, ratio) + spare > ball.y) Point() = ball;
  }

  // The bearing from him to the point, a push of the ball that way, and how far he turns for it (0x1404AB8E0).
  float AimAtThePoint(const Numbers& n) {
    At<int32_t>(entry_ - kWait) = 0;
    At<int32_t>(entry_ - kSecondWait) = 0;
    At<uint8_t>(entry_ - kFlagOne) = 0;
    At<uint8_t>(entry_ - kFlagTwo) = 0;
    At<uint8_t>(entry_ + kGivenUp) = 0;
    At<Vec3>(entry_ - kOffset) = Vec3{};
    const float bearing = BearingOfThePoint();
    const float speed = n.push_speed_mph / (TicksPerSecondAsNumber() * n.seconds_in_an_hour);
    At<float>(entry_ - kSeconds) = Within360(bearing);
    Ask<void>(pes_fn_140A8F7C0, entry_ - kOffset, entry_ - kSeconds, speed);
    return At<float>(Ask<uint64_t>(pes_fn_1404AB8E0, motion_, entry_ - kTicks));
  }

  bool FindsTheFirstDive(uint32_t needs, uint32_t cross, float turned) {
    At<uint32_t>(entry_ + kCross) = cross;
    At<uint32_t>(entry_ - kTicks) = needs;
    return Ask<uint8_t>(pes_fn_14058BD90, entry_ - kWait, entry_ - kSecondWait, entry_ - kTicks, entry_ - kPoint, entry_ - kOffset, turned,
                        entry_ - kKind, entry_ + kCross, entry_ - kFlagOne, entry_ - kFlagTwo, entry_ + kGivenUp, turn_, told_) != 0;
  }
  bool FindsTheSecondDive(uint32_t needs, uint32_t cross, float turned) {
    At<uint8_t>(entry_ + kCross) = 0;
    At<uint32_t>(entry_ - kTicks) = needs;
    At<uint32_t>(entry_ - kCrossTwo) = cross;
    return Ask<uint8_t>(pes_fn_14058E700, entry_ - kWait, entry_ - kCrossTwo, entry_ - kTicks, entry_ - kPoint, entry_ - kOffset, turned,
                        entry_ - kKind, turn_, entry_ + kGivenUp) != 0;
  }
  bool FindsTheThirdDive(uint32_t needs, uint32_t cross, float turned) {
    At<uint32_t>(entry_ - kTicks) = needs;
    At<uint32_t>(entry_ - kCrossTwo) = cross;
    return Ask<uint8_t>(pes_fn_14058C910, entry_ - kWait, entry_ + kCross, entry_ + kGivenUp, entry_ - kCrossTwo, entry_ - kTicks,
                        entry_ - kPoint, entry_ - kOffset, turned, entry_ - kKind, turn_, 0) != 0;
  }
  int32_t WaitTicks() const { return At<int32_t>(entry_ - kWait); }
  int32_t SecondWaitTicks() const { return At<int32_t>(entry_ - kSecondWait); }
  bool IsGivenUp() const { return At<uint8_t>(entry_ + kGivenUp) != 0; }
  void SetClipTime(Plan&, int32_t ticks) { Ask<void>(pes_fn_14210D200, plan_ + offsetof(Plan, clip_time), ticks); }

  uint32_t TicksToReachAtTheLine(uint32_t cross, int kind) {
    At<Vec3>(entry_ - kLinePoint) = BallAt(cross);
    At<uint8_t>(entry_ + kTickSlot) = 0;
    At<float>(entry_ - kSeconds) = 0;
    return TicksTo(turn_, entry_ - kSeconds, entry_ + kTickSlot, kind, entry_ - kLinePoint, 1, 0);
  }
  bool AsksForOneMore(int32_t& wait, uint32_t cross) {  // OPEN: what 0x14058BCF0 looks for
    const uint64_t clip = Ask<uint64_t>(pes_fn_140A48910, Main(), me_);
    At<uint32_t>(entry_ - kTicks) = cross;
    At<uint32_t>(entry_ - kCrossTwo) = cross;
    At<int32_t>(entry_ - kSeconds) = 0;
    const uint8_t jumping = At<uint8_t>(clip + kClipKind) == kPreJump;
    At<uint8_t>(entry_ + kTurn) = 0;
    At<uint8_t>(entry_ + kTickSlot) = 0;
    At<uint8_t>(entry_ + kCross) = 0;
    const bool yes = Ask<uint8_t>(pes_fn_14058BCF0, entry_ - kSeconds, entry_ - kCrossTwo, record_, entry_ - kTicks, entry_ + kCross,
                                  entry_ + kTurn, entry_ + kTickSlot, turn_, told_, jumping) != 0;
    wait = At<int32_t>(entry_ - kSeconds);
    return yes;
  }
  // The crossing tick and the lateness, which PES keeps where the next call can see them.
  void NoteLateness(uint32_t late) { At<uint32_t>(entry_ + kCross) = late; }

 private:
  const Vec3& Position() const { return At<Vec3>(motion_ + kMotionPosition); }

  const uint64_t record_, turn_, told_, asked_;
  const uint32_t me_;
  const uint64_t plan_;
  uint64_t motion_ = 0, held_ = 0;
};

// (the plan, his record, his turn, what he is told, the point, the tick, what he still needs of his jump, his height against 1.80 m)
void PlanHisSave(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Plan& plan = At<Plan>(s.gpr[RCX]);
  const uint32_t tick = At<uint32_t>(entry + 0x30);
  const float ratio = At<float>(entry + 0x40);
  Saving he(s);
  s.gpr[RSP] = entry - Saving::kFrame;
  PlanTheSave(he, plan, tick, ratio);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(14210AAD0, PrepareHisDive, {s.gpr[R8] + kRecordPlan, sizeof(Plan)})
// Both keep ticks and flags in the caller's slots of the fifth and sixth argument, above the home slots, which they have read by then.
PES_REPLACE(14210B890, PlanRoundHim, {s.gpr[RCX], sizeof(Plan)}, {s.gpr[RSP] + 0x28, 8, true}, {s.gpr[RSP] + 0x30, 8, true})
PES_REPLACE(14210BE70, PlanHisSave, {s.gpr[RCX], sizeof(Plan)}, {s.gpr[RSP] + 0x28, 8, true}, {s.gpr[RSP] + 0x30, 8, true})
