// Between PES's match and answered.hpp (0x140509D30) and doubt.hpp (0x140508600).
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "answered.hpp"
#include "doubt.hpp"

#define PES_FUNCTIONS(X) X(140A48910) X(140A3E190) X(140A489D0) X(140A62E40)                                                                   \
  X(140A48A10) X(140A48A30) X(140A627E0) X(140A57800) X(140A6CF70) X(140439E50) X(140470D60) X(140A92D40) X(141E532D0) X(141E532E0)          \
  X(140A6E340) X(140A6E5E0) X(140A53DA0) X(140A8FF10) X(140A76240) X(140439F50) X(14043A0A0) X(140A75BE0) X(140A4D350) X(140A489F0)          \
  X(140A4EB80)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x28;       // PES's stack below its caller's: what it calls runs there
constexpr uint64_t kPlayers = 0x1436F3DC8;  // the global that holds the players
// The turn: who is asked, and the match behind him.
constexpr uint64_t kTurnMan = 0x04, kTurnMatch = 0x38, kTurnOnGuard = 0x48;
constexpr uint64_t kMatchTeams = 0xE0;
// What 0x140A3E190 answers about the ball.
constexpr uint64_t kBallSequence = 0x00, kBallSide = 0x04;

class Turn {
 public:
  Turn(PesState& s, uint64_t turn) : s_(s), turn_(turn) {}

  bool OnGuard() const { return At<uint8_t>(turn_ + kTurnOnGuard) != 0; }
  int Me() const { return At<int32_t>(turn_ + kTurnMan); }
  void LooksUpHimself() {
    CallFromPesFrame(s_, pes_fn_140A48910, At<uint64_t>(kPlayers), At<uint32_t>(turn_ + kTurnMan));
    teams_ = At<uint64_t>(At<uint64_t>(turn_ + kTurnMatch) + kMatchTeams);
  }
  uint32_t BallSequence() { return At<uint32_t>(Ball() + kBallSequence); }
  int SideInPossession() { return At<int32_t>(Ball() + kBallSide); }
  int AskedOfTheSide() {
    const uint32_t side = At<uint32_t>(Ball() + kBallSide);
    const uint64_t of_side = CallFromPesFrame<uint64_t>(s_, pes_fn_140A489D0, At<uint64_t>(kPlayers), side);
    const uint64_t asked = At<uint64_t>(Ball() + kBallSide);
    return int16_t(CallFromPesFrame<uint32_t>(s_, pes_fn_140A62E40, of_side, asked));
  }

 private:
  uint64_t Ball() { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A3E190, teams_, 0); }

  PesState& s_;
  const uint64_t turn_;
  uint64_t teams_ = 0;
};

// (the turn, the action asked for) -> whether he acts at once
void ActsDespiteTheDelay(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Turn he(s, s.gpr[RCX]);
  const int action = At<int32_t>(s.gpr[RDX]);
  s.gpr[RSP] = entry - kFrame;
  const bool at_once = pes::keeper_shot::ActsAtOnce(he, action);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = at_once;
}

using pes::keeper_shot::Numbers;

constexpr uint64_t kDoubtFrame = 0x1A8;  // as kFrame, of 0x140508600
// What PES lends its callees lies on its stack, and some of it is read back after them: the same places.
constexpr uint64_t kPoint = 0x50, kBallward = 0x60, kMyTurn = 0x64, kBackward = 0x78, kAsked = 0x7C, kBallFar = 0x80, kReach = 0x84,
                   kManAhead = 0x88, kManThen = 0x94, kManMeets = 0xA0;
constexpr uint64_t kGlobalBall = 0x40, kGlobalField = 0x2AA8;
constexpr uint64_t kFieldBoxLine = 0x18, kFieldBoxHalfWidth = 0x1C;
constexpr uint64_t kTeamDirection = 0x254, kTeamFlag6E7 = 0x6E7;  // OPEN: what 0x6E7 says
constexpr uint64_t kMatchAnalysis = 0x18, kAnalysisAim = 0x2482C, kAnalysisShot = 0x24840;
// The shot's list: {man, tick he gets to it} by side, and each man's place in it.
constexpr uint64_t kShotEntry = 8, kShotEntryTick = 4, kShotPlaces = 0xB2;
constexpr uint64_t kMotionPosition = 0x55C, kMotionVelocity = 0x574, kMotionAction = 0x5D0;
constexpr uint64_t kClipMotion = 0x01, kClipFlags = 0x08, kClipNow = 0x1A, kClipContact = 0x1C, kClipUnknown39 = 0x39;
constexpr uint32_t kClipMarked = 1u << 9;  // OPEN

struct Vec {
  float x, y, z;
};

class Shot {
 public:
  Shot(PesState& s, uint64_t teams, uint32_t me, uint64_t stack)
      : s_(s), teams_(teams), stack_(stack), me_(int(me)), my_side_(me_ >= 11 && me_ < 22 ? 1 : 0) {}

  int Me() const { return me_; }
  void LooksUpHimself() {
    ball_ = At<uint64_t>(Players() + kGlobalBall);
    mine_ = Ask<uint64_t>(pes_fn_140A48A10, Players(), uint32_t(me_));
    team_ = Ask<uint64_t>(pes_fn_140A48A30, Players(), uint32_t(my_side_));
    analysis_ = At<uint64_t>(teams_ + kMatchAnalysis);
    field_ = At<uint64_t>(Players() + kGlobalField);
    shot_ = analysis_ + kAnalysisShot;
  }
  float BoxLine() const { return At<float>(field_ + kFieldBoxLine); }
  float AimTowardHisGoal() const { return float(-At<int8_t>(team_ + kTeamDirection)) * At<float>(analysis_ + kAnalysisAim); }
  float AimAcross() const { return At<Vec>(analysis_ + kAnalysisAim).z; }
  float HalfWidth() const { return At<float>(field_ + kFieldBoxHalfWidth); }
  float MyTurn() const {
    if (uint32_t(me_) > 21) return 0.0f;
    return ManTurn(me_);
  }
  float ManTurn(int man) const {
    const int side_start = man >= 11 ? 11 : 0;
    return At<float>(shot_ + uint64_t(At<uint8_t>(shot_ + kShotPlaces + int64_t(man)) + side_start) * kShotEntry + kShotEntryTick);
  }
  void KeepsMyTurn(float turn) { At<float>(stack_ + kMyTurn) = turn; }
  bool SomebodyHasTheBall() { return Ask<uint32_t>(pes_fn_140A627E0, teams_, 0) <= 21; }
  float BallHeight() { return At<Vec>(Ball()).y; }
  // The first of the other side to get to it.
  float FirstTurn() const { return At<float>(shot_ + uint64_t(my_side_ ^ 1) * 11 * kShotEntry + kShotEntryTick); }
  void ClearsThePoint() { At<Vec>(stack_ + kPoint) = {}; }
  void TakesThePointAt(uint32_t tick) {
    const uint64_t at = Predicted(tick);
    if (at != stack_ + kPoint) At<Vec>(stack_ + kPoint) = At<Vec>(at);
  }
  float HeightAt(uint32_t tick) { return At<Vec>(Predicted(tick)).y; }

  // The ways of the ball and of him to the point of the shot.
  void MeasuresTheShot(uint32_t tick, const Numbers& n) {
    Ask<void>(pes_fn_140439E50, stack_ + kBallward, stack_ + kPoint, Ball());
    const uint64_t ball = Ball();
    At<float>(stack_ + kBallFar) = Between(Point(), At<Vec>(ball));
    Ask<void>(pes_fn_140470D60, stack_ + kBallward, stack_ + kBackward, n.turned_deg);
    const float my_way = Between(Mine(), Point());
    const float second = Ask<float>(pes_fn_141E532D0), ticks = float(int(tick));
    float share = 0.0f;
    if (0.0f < ticks) share = ticks < second ? ticks / (second - 0.0f) : 1.0f;
    At<float>(stack_ + kReach) = my_way + (share * 100.0f * n.stretch_cm_per_s / 100.0f + 0.0f);
    to_point_ = Bearing(Point().x, Point().z, Mine().x, Mine().z);
  }

  int ManAt(int side, int place) const { return At<int32_t>(shot_ + uint64_t(side * 11 + place) * kShotEntry); }
  void LooksAtMan(int man) {
    his_ = Ask<uint64_t>(pes_fn_140A48A10, Players(), uint64_t(int64_t(man)));
    action_ = At<int32_t>(his_ + kMotionAction);
    clip_ = Ask<uint64_t>(pes_fn_140A48910, Players(), uint64_t(int64_t(man)));
  }
  int ManAction() const { return action_; }
  int ManActionNow() const { return At<int32_t>(his_ + kMotionAction); }
  bool ManHasClip() const { return clip_ != 0; }
  bool IsKickMotion() { return Ask<bool>(pes_fn_140A6E340, ClipMotion()); }
  bool IsOtherTouchMotion() { return Ask<bool>(pes_fn_140A6E5E0, ClipMotion()); }
  bool ClipIsMarked() const { return (At<uint32_t>(clip_ + kClipFlags) & kClipMarked) != 0; }
  uint16_t ClipContact() const { return At<uint16_t>(clip_ + kClipContact); }
  uint16_t ClipFrame() const { return At<uint16_t>(clip_ + kClipNow); }
  bool OwnSide(int side) const { return side == my_side_; }
  bool TeamLeavesItsMen() const { return At<uint8_t>(team_ + kTeamFlag6E7) != 0; }
  uint32_t TicksPerSecondWhole() { return Ask<uint32_t>(pes_fn_141E532E0); }
  float TicksPerSecond() { return Ask<float>(pes_fn_141E532D0); }

  // With the shot met at my turn of it.
  bool StandsInTheShotsWay(int man, const Numbers& n) {
    const uint64_t ball = Ball();
    return Ask<bool>(pes_fn_140A53DA0, teams_, uint64_t(int64_t(man)), ball, At<float>(stack_ + kBackward), n.shot_cone_deg,
                     n.shot_cone_reach_m, 0.0f);
  }
  bool BallHasFarToGo(const Numbers& n) const { return At<float>(stack_ + kBallFar) > n.ball_cone_short_m; }
  bool ComesAcrossTheBall(const Numbers& n) {
    const float ticks = Rounded(Ask<float>(pes_fn_141E532D0) * n.ahead_s + n.ahead_round);
    At<Vec>(stack_ + kManAhead) = After(his_, ticks);
    return Ask<bool>(pes_fn_140A8FF10, stack_ + kManAhead, stack_ + kPoint, At<float>(stack_ + kBallward), n.ball_cone_deg,
                     At<float>(stack_ + kBallFar) - n.ball_cone_short_m, 0.0f);
  }

  // With the shot met at a given tick.
  bool IsBetweenUs(uint32_t tick, const Numbers& n) {
    At<Vec>(stack_ + kManThen) = After(his_, float(uint64_t(tick)));
    return Ask<bool>(pes_fn_140A8FF10, stack_ + kManThen, mine_ + kMotionPosition, to_point_, n.reach_wide_m, At<float>(stack_ + kReach), 0.0f);
  }
  bool RunsPastMe(uint32_t tick, const Numbers& n) {
    const float ticks = float(uint64_t(tick));
    const Vec at = At<Vec>(his_ + kMotionPosition), speed = At<Vec>(his_ + kMotionVelocity);
    const float moved_x = at.x - (ticks * speed.x + at.x), moved_z = at.z - (ticks * speed.z + at.z);
    const Vec& heads = At<Vec>(Ask<uint64_t>(pes_fn_140A76240, his_));
    if (!(moved_z * moved_z + moved_x * moved_x > Squared(At<Vec>(his_ + kMotionPosition), heads))) return false;
    const uint64_t where = Ask<uint64_t>(pes_fn_140A76240, his_);
    return Ask<bool>(pes_fn_140A8FF10, where, mine_ + kMotionPosition, to_point_, n.heading_wide_m, At<float>(stack_ + kReach), 0.0f);
  }
  bool IsOnMyLine(uint32_t tick, const Numbers& n) {
    const float ticks = float(uint64_t(tick));
    const Vec me = After(mine_, ticks), point = Point();
    const float my_line = Bearing(point.x, point.z, me.x, me.z);
    const float facing = Ask<float>(pes_fn_140439F50, analysis_, uint32_t(me_));
    const float line = std::fabs(Ask<float>(pes_fn_14043A0A0, my_line, facing)) > n.before_him_deg ? facing : my_line;
    const Vec his = After(his_, ticks);
    const float his_line = Bearing(Point().x, Point().z, his.x, his.z);
    if (!(n.same_line_deg >= std::fabs(Ask<float>(pes_fn_14043A0A0, line, his_line)))) return false;
    return Ask<int>(pes_fn_140A75BE0, mine_) >= n.skill_from;
  }
  bool IsNearerThanHeIs(uint32_t tick) const {  // true: the man is farther from the point than I, and does not count
    const float ticks = float(uint64_t(tick));
    return Squared(After(his_, ticks), Point()) > Squared(After(mine_, ticks), Point());
  }

  bool HasClipNotCounting(const Numbers& n) const {
    return clip_ != 0 && At<int8_t>(clip_ + kClipMotion) == n.motion_21 && At<uint8_t>(clip_ + kClipUnknown39) == 1;
  }
  bool BallIsWithinHisReach(int man, uint32_t tick, bool at_his_turn, const Numbers& n) {
    At<Vec>(stack_ + kManMeets) = After(his_, Rounded(At<float>(stack_ + kMyTurn)));
    const uint32_t meets = Ask<uint32_t>(pes_fn_140A4D350, ball_, stack_ + kManMeets);
    const uint64_t ball_then = Predicted(at_his_turn ? meets : tick);
    const uint64_t body = Ask<uint64_t>(pes_fn_140A489F0, Players(), uint64_t(int64_t(man)));
    At<int32_t>(stack_ + kAsked) = n.reach_asked;
    const float reach = Ask<float>(pes_fn_140A4EB80, body, stack_ + kAsked) + n.head_over_m;
    return !(At<Vec>(ball_then).y > reach);
  }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  static uint64_t Players() { return At<uint64_t>(kPlayers); }
  uint64_t Ball() { return Ask<uint64_t>(pes_fn_140A57800, ball_); }
  uint64_t Predicted(uint32_t tick) { return Ask<uint64_t>(pes_fn_140A6CF70, ball_, tick); }
  Vec Point() const { return At<Vec>(stack_ + kPoint); }
  Vec Mine() const { return At<Vec>(mine_ + kMotionPosition); }
  int ClipMotion() const { return At<int8_t>(clip_ + kClipMotion); }
  static float Rounded(float ticks) { return float(uint64_t(uint32_t(int64_t(ticks)))); }
  static Vec After(uint64_t motion, float ticks) {
    const Vec at = At<Vec>(motion + kMotionPosition), speed = At<Vec>(motion + kMotionVelocity);
    return {ticks * speed.x + at.x, ticks * speed.y + at.y, ticks * speed.z + at.z};
  }
  static float Squared(const Vec& a, const Vec& b) {
    const float x = a.x - b.x, z = a.z - b.z;
    return z * z + x * x;
  }
  static float Between(const Vec& a, const Vec& b) { return std::sqrt(Squared(a, b)); }
  // Degrees from (from_x, from_z) to (x, z), 0 for the same place.
  float Bearing(float x, float z, float from_x, float from_z) {
    constexpr float kTurn = 6.28318548f, kDegrees = 57.2957764f;
    if (z == from_z && x == from_x) return 0.0f;
    float radians = Ask<float>(pes_fn_140A92D40, x - from_x, z - from_z);
    if (0.0f > radians) radians += kTurn;
    return radians * kDegrees;
  }

  PesState& s_;
  const uint64_t teams_, stack_;
  const int me_, my_side_;
  uint64_t ball_ = 0, mine_ = 0, team_ = 0, analysis_ = 0, field_ = 0, shot_ = 0, his_ = 0, clip_ = 0;
  int action_ = 0;
  float to_point_ = 0;
};

// (the match's teams, the goalkeeper, the tick asked about or -1 for his own turn) -> whether the shot is in doubt
void IsTheShotInDoubt(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Shot he(s, s.gpr[RCX], uint32_t(s.gpr[RDX]), entry - kDoubtFrame);
  const int tick = int32_t(s.gpr[R8]);
  s.gpr[RSP] = entry - kDoubtFrame;
  const bool doubt = pes::keeper_shot::ShotIsInDoubt(he, tick);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = doubt;
}

}  // namespace

PES_REPLACE_ANSWERS(140509D30, ActsDespiteTheDelay, 1)
PES_REPLACE_ANSWERS(140508600, IsTheShotInDoubt, 1)
