// Between PES's match and rule.hpp: (his view of the pressure, the teams, himself, his senses) -> yes or no
#include <cmath>
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../kick_memory.hpp"
#include "../pes_replace.hpp"
#include "rule.hpp"

#define PES_FUNCTIONS(X)                                                                                                             \
  X(140A48A30) X(140A489F0) X(140A48A10) X(140A48910) X(14124DAD0) X(140A92D40) X(140A794C0) X(140A3E190) X(140A6E450) X(140A6E0F0) \
  X(140A6E3C0) X(140A6E4B0) X(140A6E580) X(140439FE0) X(140439F50) X(14043A0A0) X(14069A3E0) X(140439E50) X(140481B00) X(140477130) \
  X(141E532D0) X(140458740) X(140A4C930) X(140A4C720) X(140A4FEA0) X(140A72E70) X(140A57720) X(140A57800) X(140A6E300) X(140A8F890) \
  X(140A4C820) X(141E532E0) X(140A3E7D0) X(140A60530) X(140A6CE10) X(140A71480) X(140A6CF70) X(140A90D30)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;
using pes::kick::NearTo;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x298;
constexpr uint64_t kTeamsAnalysis = 0x18, kTeamsScene = 0xE0, kTeamSetting = 0x6D4, kTeamAttackBearing = 0x250;
constexpr uint64_t kPlayOnPitch = 0x1748, kActionMotion = 0x01, kRecordHeight = 0x31;
constexpr uint64_t kMotionFacing = 0x554, kMotionAt = 0x55C;
constexpr uint64_t kAnalysisBall = 0x2482C, kAnalysisManOnTheBall = 0x2483C;
constexpr uint64_t kSensesTicksWithBall = 0x0C, kSensesBall = 0x40, kSensesHolds = 0x6C, kSensesMeets = 0x6E;
constexpr uint64_t kPressedRings = 0x14;

class Man {
 public:
  Man(PesState& s, uint64_t view, uint64_t teams, uint64_t himself, uint64_t senses)
      : s_(s), view_(view), teams_(teams), he_(At<Himself>(himself)), senses_(senses), ball_at_(At<Vec3>(senses + kSensesBall)) {}

  void LookAtHimself() {
    analysis_ = At<uint64_t>(teams_ + kTeamsAnalysis);
    scene_ = At<uint64_t>(teams_ + kTeamsScene);
    play_ = At<uint64_t>(Main() + kMainMatch);
    field_ = At<uint64_t>(Main() + kMainField);
    ball_ = At<uint64_t>(Main() + kMainBall);
    team_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), he_.side);
    record_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A489F0, Main(), he_.player);
    motion_ = Motion(he_.player);
    action_ = Action(he_.player);
  }
  int TeamSetting() const { return At<int32_t>(team_ + kTeamSetting); }
  float HeightInMetres() {
    return float(At<uint8_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_14124DAD0, record_) + kRecordHeight)) / 100.f;
  }
  float OwnGoalX() const { return IsAtTheLowEnd() ? At<float>(field_) : -At<float>(field_); }
  float BallX() const { return ball_at_.x; }
  float BallZ() const { return ball_at_.z; }
  float BallHeight() const { return ball_at_.y; }
  float Forward() const { return he_.forward; }
  float BearingToOwnGoal() {
    const float goal = OwnGoalX();
    if (ball_at_.z == 0.f && goal == ball_at_.x) return 0.f;
    float bearing = CallFromPesFrame<float>(s_, pes_fn_140A92D40, goal - ball_at_.x, 0.f - ball_at_.z);
    if (0.f > bearing) bearing += 6.2831855f;
    return bearing * 57.295776f;
  }
  void SortByTheBall() { CallFromPesFrame(s_, pes_fn_140A794C0, AddressOf(by_ball_), teams_, senses_ + kSensesBall, 0); }
  uint32_t OpponentByTheBall(int i) const { return by_ball_.list.others[OtherSide()][i].player; }
  float HisDistanceToTheBall(int i) const { return by_ball_.list.others[OtherSide()][i].squared_distance; }
  bool HoldsTheBall() const { return At<uint8_t>(senses_ + kSensesHolds) != 0; }
  bool IsMeetingIt() const { return At<uint8_t>(senses_ + kSensesMeets) != 0; }
  bool IsAFreeSceneOfHisSide(const pes::get_rid_of_it::Numbers& n) {
    const int32_t kind = At<int32_t>(Scene());
    for (const int free : n.free_scene_kinds)
      if (kind == free) return At<int32_t>(Scene() + 4) == he_.side;
    return false;
  }

  bool IsPlaying(uint32_t man) const { return At<uint8_t>(play_ + kPlayOnPitch + man) != 0; }
  void LookAtOpponent(uint32_t man) {
    his_motion_ = Motion(man);
    his_action_ = Action(man);
  }
  bool OpponentIsOutOfIt() {
    return Is(pes_fn_140A6E450) || Is(pes_fn_140A6E0F0) || CallFromPesFrame<bool>(s_, pes_fn_140A6E3C0, his_action_) || Is(pes_fn_140A6E4B0);
  }
  bool OpponentIsInTheOtherState() { return Is(pes_fn_140A6E580); }
  float AngleBehind(uint32_t man) {
    const float to_him = CallFromPesFrame<float>(s_, pes_fn_140439FE0, analysis_, he_.player, man);
    const float other = CallFromPesFrame<float>(s_, pes_fn_140439F50, analysis_, he_.player);
    return std::fabs(CallFromPesFrame<float>(s_, pes_fn_14043A0A0, other, to_him));
  }
  float MyDistanceToTheBall() const {
    const Vec3& at = At<Vec3>(motion_ + kMotionAt);
    const Vec3& ball = At<Vec3>(analysis_ + kAnalysisBall);
    const float dz = at.z - ball.z, dx = at.x - ball.x;
    return std::sqrt(dz * dz + dx * dx);
  }
  float FirstRing() { return Ring(0); }
  float SecondRing() { return Ring(1); }
  float OpponentsBearingToTheBall() {
    float room[2];
    return At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_140439E50, AddressOf(room), his_motion_ + kMotionAt, senses_ + kSensesBall));
  }
  float OpponentFacesOff(float bearing) { return CallFromPesFrame<float>(s_, pes_fn_140481B00, his_motion_ + kMotionFacing, bearing); }
  float OpponentSpeed() { return CallFromPesFrame<float>(s_, pes_fn_140477130, his_motion_); }
  float OpponentRunsOff(float bearing, float moving_mps) { return RunsOff(his_motion_, bearing, moving_mps); }

  bool MayClearFromHere() { return CallFromPesFrame<bool>(s_, pes_fn_140A4C930, teams_, he_.player, ball_at_.x); }
  bool LineForbids(float slack) {
    const float own = he_.forward * At<float>(field_) * -1.f;
    return CallFromPesFrame<bool>(s_, pes_fn_140A4C720, own, ball_at_.x, End(), slack);
  }
  // Without the ball: running the way of the attack, or (the man on the ball) at least facing it.
  bool IsRunningOnWithIt(const pes::get_rid_of_it::Numbers& n) {
    const float attack = AttackBearing();
    const float a_frame = n.moving_mps / Fps();
    const float run = CallFromPesFrame<float>(s_, pes_fn_140458740, motion_, a_frame);
    const float off = CallFromPesFrame<float>(s_, pes_fn_14043A0A0, run, attack);
    if (!IsTheManOnTheBall()) return false;
    if (n.facing_deg > std::fabs(off)) return true;
    const float facing = CallFromPesFrame<float>(s_, pes_fn_14043A0A0, At<float>(motion_ + kMotionFacing), AttackBearing());
    return n.facing_deg > std::fabs(facing);
  }
  float AttackBearing() const { return At<float>(team_ + kTeamAttackBearing); }
  uint8_t MatesTheWay(float way, const pes::get_rid_of_it::Numbers& n) {
    return CallFromPesFrame<uint8_t>(s_, pes_fn_140A4FEA0, teams_, he_.side, senses_ + kSensesBall, way, n.free_way_deg, n.free_way_m, 0.f,
                                     uint8_t(0));
  }
  void NoteWhereTheBallIs() {
    uint8_t end = End();
    CallFromPesFrame(s_, pes_fn_140A72E70, field_, ball_at_.x, ball_at_.z, AddressOf(end));
  }
  float FieldAt18() const { return At<float>(field_ + 0x18); }
  void LookAtTheBall() { CallFromPesFrame(s_, pes_fn_140A57720, ball_); }
  float RealBallHeight() { return At<Vec3>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A57800, ball_)).y; }
  bool HisActionSaysSo() { return CallFromPesFrame<bool>(s_, pes_fn_140A6E300, int32_t(At<int8_t>(action_ + kActionMotion))); }
  float SquaredDistanceToTheCorner() {
    Vec3 corner;
    corner.x = (0.f > ball_at_.x ? -1.f : 1.f) * At<float>(field_);
    corner.y = 0.f;
    corner.z = (0.f <= ball_at_.z ? 1.f : -1.f) * At<float>(field_ + 4);
    return CallFromPesFrame<float>(s_, pes_fn_140A8F890, senses_ + kSensesBall, AddressOf(corner));
  }
  bool MayClearSoFarOut() { return CallFromPesFrame<bool>(s_, pes_fn_140A4C820, teams_, he_.player, he_.side); }
  bool IsTheManOnTheBall() const { return At<int32_t>(analysis_ + kAnalysisManOnTheBall) == he_.player; }
  bool HasHeldItOverASecond() {
    const uint32_t held = At<uint32_t>(senses_ + kSensesTicksWithBall);
    return held > CallFromPesFrame<uint32_t>(s_, pes_fn_141E532E0);
  }
  void LookAtTheScene() { seen_ = Scene(); }
  bool SceneIsHisSides() const { return At<int32_t>(seen_ + 4) == he_.side; }
  bool SceneSaysGo() {
    const uint8_t what = CallFromPesFrame<uint8_t>(s_, pes_fn_140A60530, SceneEntry());
    return CallFromPesFrame<bool>(s_, pes_fn_140A6CE10, seen_, what, 0);
  }
  bool SceneIsThrowLike() const { return At<int32_t>(seen_) == 14 && uint32_t(At<int32_t>(seen_ + 0x38) - 1) <= 1; }
  bool SceneEntryIsHisSides() {
    if (CallFromPesFrame<uint8_t>(s_, pes_fn_140A60530, SceneEntry()) == 0) return false;
    return At<int32_t>(SceneEntry()) == he_.side;
  }
  float Danger() { return CallFromPesFrame<float>(s_, pes_fn_140A71480, analysis_, uint32_t(int32_t(he_.forward))); }
  bool CrossesTheGoalMouth(uint32_t frame) {
    const uint64_t before = BallIn(frame - 1), after = BallIn(frame);
    const float half = At<float>(field_ + 8);
    const float x = IsAtTheLowEnd() ? At<float>(field_) : -At<float>(field_);
    Vec3 one{x, 0.f, 0.f - half}, other{x, 0.f, half + 0.f};
    float met[4];
    CallFromPesFrame(s_, pes_fn_140A90D30, AddressOf(met), before, after, AddressOf(other), AddressOf(one));
    return met[1] >= 0.f;
  }

 private:
  uint8_t End() const { return uint8_t(int32_t(he_.forward)); }
  bool IsAtTheLowEnd() const { return End() == 255; }  // he attacks toward -x
  uint32_t OtherSide() const { return uint32_t(he_.side) <= 1 ? uint32_t(he_.side == 0) : 0; }
  uint64_t Motion(uint32_t man) { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man); }
  uint64_t Action(uint32_t man) { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48910, Main(), man); }
  uint64_t Scene() { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A3E190, scene_, 0); }
  uint64_t SceneEntry() { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A3E7D0, scene_, AddressOf(entry_), 0); }
  uint64_t BallIn(uint32_t frames) { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A6CF70, ball_, frames); }
  bool Is(void (*question)(PesState&)) {
    return CallFromPesFrame<bool>(s_, question, int32_t(At<int8_t>(his_action_ + kActionMotion)));
  }
  float Ring(int which) {
    return At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_14069A3E0, view_, uint32_t(0xFF)) + kPressedRings + uint64_t(which) * 4);
  }
  float Fps() { return CallFromPesFrame<float>(s_, pes_fn_141E532D0); }
  float RunsOff(uint64_t motion, float bearing, float moving_mps) {
    const float a_frame = moving_mps / Fps();
    const float run = CallFromPesFrame<float>(s_, pes_fn_140458740, motion, a_frame);
    return std::fabs(CallFromPesFrame<float>(s_, pes_fn_14043A0A0, run, bearing));
  }

  PesState& s_;
  const uint64_t view_, teams_;
  const Himself& he_;
  const uint64_t senses_;
  const Vec3& ball_at_;
  uint64_t analysis_ = 0, scene_ = 0, play_ = 0, field_ = 0, ball_ = 0, team_ = 0, record_ = 0, motion_ = 0, action_ = 0;
  uint64_t his_motion_ = 0, his_action_ = 0, seen_ = 0;
  struct {
    NearTo list;
    uint64_t room;
  } by_ball_{};
  uint64_t entry_[4] = {};
};

void MustHeGetRidOfIt(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Man he(s, s.gpr[RCX], s.gpr[RDX], s.gpr[R8], s.gpr[R9]);
  s.gpr[RSP] = entry - kFrame;
  s.gpr[RAX] = pes::get_rid_of_it::Must(he, {});
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ANSWERS(140699960, MustHeGetRidOfIt, 1)
