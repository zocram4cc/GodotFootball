// The post play (action 0x2B) where PES asks it: what post_play.hpp's Match asks, read out of PES's memory, and PES's functions.
#include <cmath>
#include <cstdint>

#include "../defence_memory.hpp"
#include "../pes_replace.hpp"
#include "../runs/memory.hpp"
#include "../runs/runs.hpp"
#include "../team_shape.hpp"
#include "post_play.hpp"

#define PES_FUNCTIONS(X)                                                                                                                             \
  X(1404C8E60) X(140593290) X(140A489D0) X(140A48A10) X(140A50250) X(140A627E0) X(140A64030) X(140A714E0) X(1405969B0) X(140A3E190) X(140A62EA0)   \
  X(141E532D0) X(140A4C9A0) X(140A40050) X(140A4E120) X(140A4C720) X(140A62850) X(140458740) X(14043A0A0) X(140A6C6D0) X(14043C430)   \
  X(1404C8DC0) X(140439EF0) X(140439FE0) X(140A53DA0) X(140A4E720) X(140A8FF10) X(140A62960) X(140A62690) X(140A48910) X(140A6E150)               \
  X(1405A4830) X(14044E020) X(140A40000) X(140A61E00) X(1404C8EA0) X(140A401C0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::Call;
using pes::Vec3;
using pes::runs::Context;
using pes::runs::kBodyX;
using pes::shape::AddressOf;
using pes::shape::Main;
using namespace pes::post_play;

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8, R9 = 9 };

constexpr uint64_t kMainMatch = 0x270, kMainPitch = 0x2AA8, kAnalysisOfMatchAi = 0x18, kEventsOfMatchAi = 0xE0, kMatchClock = 0x1198,
                   kAnalysisBall = 0x2482C, kAnalysisManOnTheBall = 0x2483C, kAnalysisNearest = 0x22E4C, kAnalysisNearestBytes = 0xC8,
                   kAnalysisSideBytes = 0x58;
constexpr uint64_t kTeamRoles = 0x4C00, kTeamRunNotes = 0x288, kTeamRunNoteBytes = 0x40, kNoteCrossWaits = 0x14, kTeamPressure = 0xC060;
constexpr uint64_t kEventKind = 0x00, kEventWho = 0x04, kEventFrame = 0x10, kBodyFacing = 0x554, kMotionCode = 0x01;
constexpr uint64_t kRunKinds = 0xE5;  // of the run's object: the kind of each man's post play, by his number
constexpr int kPlayKick = 16;
constexpr float kVelocity = 0.6944444444444444f;  // over the frames of a second: what the predictions look ahead

class PesMatch : public Match {
 public:
  // team: the block the positions' way and the orders' gate are read from (the run's own argument, or the manager's).
  PesMatch(PesState& s, const Context& c, uint64_t team) : s_(s), c_(c), team_(team), orders(team) {}

  int Side() const override { return c_.side; }
  Pitch ThePitch() override {
    const uint64_t pitch = At<uint64_t>(Main() + kMainPitch);
    return {At<float>(pitch + 0x18), At<float>(pitch + 0x1C), At<float>(pitch + 0x20)};
  }
  bool InPlay() override { return At<int32_t>(At<uint64_t>(Main() + kMainMatch) + pes::shape::kMatchPlay) == pes::shape::kInPlay; }
  bool WeHaveTheBall() override { return At<uint8_t>(c_.team + pes::defence::kTeamHasTheBall) != 0; }
  bool PostPlayIsOn() override { return Call<bool>(s_, pes_fn_140593290, c_.match_ai, c_.side, 0); }
  bool IsUrgedOn(int which) override { return Call<int>(s_, pes_fn_140A50250, c_.match_ai, c_.side, which) > 0; }

  float Up(uint32_t player) override { return Forward() * At<float>(Body(player) + kBodyX); }
  float Across(uint32_t player) override { return At<float>(Body(player) + kBodyX + 8); }
  float Facing(uint32_t player) override { return At<float>(Body(player) + kBodyFacing); }
  float BallUp() override { return At<float>(Analysis() + kAnalysisBall) * Forward(); }
  float BallAcross() override { return At<float>(Analysis() + kAnalysisBall + 8); }
  float AttackHeading() override { return At<float>(team_ + pes::defence::kTeamAttackHeading); }
  bool IsBeyond(uint32_t player, float margin) override { return Past(X(player), At<float>(Analysis() + kAnalysisBall), margin); }
  bool BallIsBeyond(uint32_t player, float margin) override { return Past(At<float>(Analysis() + kAnalysisBall), X(player), margin); }
  bool IsPastHim(uint32_t carrier, uint32_t player, float margin) override { return Past(X(carrier), X(player), margin); }
  bool HasTimeOnTheBall(uint32_t player, float margin) override { return Call<bool>(s_, pes_fn_140A4C9A0, c_.match_ai, player, margin); }

  uint32_t Carrier() override { return Call<uint32_t>(s_, pes_fn_140A627E0, c_.match_ai, 0); }
  uint32_t ManOfTheBall() override { return At<uint32_t>(Analysis() + kAnalysisManOnTheBall); }
  uint32_t OurPasser() override { return Call<uint32_t>(s_, pes_fn_1405969B0, c_.match_ai, c_.side); }
  float CarrierLoss(uint32_t player) override { return Call<float>(s_, pes_fn_1404C8E60, Analysis(), player); }
  uint32_t MarkerOf(uint32_t player) override { return Call<uint32_t>(s_, pes_fn_140A62850, c_.match_ai, player); }
  uint32_t InOrderOfRank(int side, int nth) override {
    const uint64_t measures = Call<uint64_t>(s_, pes_fn_140A714E0, Analysis(), At<uint8_t>(team_ + pes::defence::kTeamForward));
    return At<uint32_t>(measures + 8 * uint64_t(side * int(kTeamSize) + nth));
  }
  uint32_t Keeper(int side) override { return Call<uint32_t>(s_, pes_fn_140A62690, c_.match_ai, side); }
  uint32_t OtherLeftOut(int side) override { return Call<uint32_t>(s_, pes_fn_140A62960, c_.match_ai, side); }
  bool IsOnThePitch(uint32_t player) override {
    return player < kPlayers && At<uint8_t>(At<uint64_t>(Main() + kMainMatch) + pes::shape::kMatchOnPitch + player) != 0;
  }

  int RoleHanded(uint32_t number) override { return At<int32_t>(c_.team + kTeamRoles + 4 * number); }
  int RoleGiven(uint32_t number) override { return At<int32_t>(team_ + kTeamRoles + 4 * number); }
  bool HasStyle(uint32_t player, int style) override {
    const uint64_t styles = Call<uint64_t>(s_, pes_fn_140A489D0, Main(), c_.side);
    return Call<bool>(s_, pes_fn_140A64030, player, style, styles, team_);
  }
  int Order(uint32_t number) override { return At<int32_t>(c_.team + pes::runs::kTeamStates + 4 * number); }
  bool HasOrderGroup(int order) override { return Call<int>(s_, pes_fn_140A40050, order) != 0; }
  bool CrossWaits(uint32_t number) override { return At<uint8_t>(c_.team + kTeamRunNotes + kTeamRunNoteBytes * number + kNoteCrossWaits) != 0; }
  Kind KindOfHisRun(uint32_t number) override { return At<Kind>(c_.team + kTeamRunNotes + kTeamRunNoteBytes * number); }
  uint32_t SinceLast(uint32_t player, int order) override { return Call<uint32_t>(s_, pes_fn_140A4E120, c_.match_ai, player, order); }
  bool IsFree(uint32_t player) override {
    const int32_t order = At<int32_t>(c_.team + pes::runs::kTeamStates + 4 * (player < kPlayers ? player % kTeamSize : 0));
    return Call<bool>(s_, pes_fn_140A40000, order, kPostPlayOrder, player, orders);
  }
  bool MayStillTakePart(uint32_t player) override { return Call<bool>(s_, pes_fn_1405A4830, c_.match_ai, player, 0, 1); }
  int Ability(uint32_t player, int which) override { return Call<uint8_t>(s_, pes_fn_140A61E00, c_.match_ai, player, which); }
  float Pressure(uint32_t player) override { return Call<float>(s_, pes_fn_14044E020, c_.team + kTeamPressure, player); }

  float FpsAsFloat() override { return Call<float>(s_, pes_fn_141E532D0); }
  float SpeedSquared(uint32_t player) override {
    const Vec3 v = Velocity(player);
    return v.z * v.z + v.x * v.x;
  }
  float PerTick(float kmh) override { return Call<float>(s_, pes_fn_14043C430, kmh); }
  float PerTickToo(float kmh) override { return Call<float>(s_, pes_fn_1404C8DC0, kmh); }
  float Course(uint32_t player) override {
    const uint64_t body = Body(player);
    return Call<float>(s_, pes_fn_140458740, body, PerFrame());
  }
  float Bearing(const Vec3& from, const Vec3& to) override { return Call<float>(s_, pes_fn_140439EF0, AddressOf(from), AddressOf(to)); }
  Vec3 Place(uint32_t player) override { return At<Vec3>(Body(player) + kBodyX); }
  Vec3 BallPlace() override { return At<Vec3>(Analysis() + kAnalysisBall); }
  float BearingBetween(uint32_t from, uint32_t to) override { return Call<float>(s_, pes_fn_140439FE0, Analysis(), from, to); }
  float Turn(float from, float to) override { return Call<float>(s_, pes_fn_14043A0A0, from, to); }
  bool IsCarrying(uint32_t player) override { return Call<bool>(s_, pes_fn_140A6E150, Motion(player, true)); }
  int Motion(uint32_t player) override { return Motion(player, false); }
  bool ManInCone(uint32_t of, const Vec3& at, float bearing, float cone, float reach) override {
    return Call<bool>(s_, pes_fn_140A53DA0, c_.match_ai, of, AddressOf(at), bearing, cone, reach, 0.0f);
  }
  bool OpponentInCone(uint32_t of, float bearing, float cone, float reach, bool urged, bool close) override {
    return Call<bool>(s_, pes_fn_140A4E720, c_.match_ai, of, bearing, cone, reach, uint8_t(urged), uint8_t(close), 0.0f);
  }
  bool InTheLane(const Vec3& him, const Vec3& from, float bearing, float width, float reach) override {
    return Call<bool>(s_, pes_fn_140A8FF10, AddressOf(him), AddressOf(from), bearing, width, reach, 0.0f);
  }
  float DistanceSquared(uint32_t a, uint32_t b) override { return Call<float>(s_, pes_fn_1404C8EA0, Analysis(), a, b); }
  float NearestOpponent(uint32_t player, uint32_t& who) override {  // the first of the other side in the man's list
    const uint64_t list = ListOf(player) + kAnalysisSideBytes * uint64_t(Opposite());
    who = At<uint32_t>(list);
    return At<float>(list + 4);
  }

  bool EventIsAKickToHim(uint32_t player) override {
    const int32_t kind = At<int32_t>(Event() + kEventKind);
    return (uint32_t(kind - 1) <= 2 || kind == kPlayKick) && EventNames(player);
  }
  int SinceEvent() override {
    const uint32_t now = At<uint32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchClock);
    return int(std::fabs(float(int32_t(now - At<uint32_t>(Event() + kEventFrame)))));
  }
  bool EventNames(uint32_t player) override {
    return Call<uint32_t>(s_, pes_fn_140A62EA0, c_.match_ai, At<uint64_t>(Event() + kEventWho)) == player;
  }
  int RunAge(uint32_t number) override {
    const uint64_t latest = Call<uint64_t>(s_, pes_fn_140A401C0, c_.team + pes::runs::kTeamHistory + pes::runs::kHistoryBytes * number, 0);
    return int(At<uint32_t>(latest + pes::runs::kHistoryNow) - At<uint32_t>(latest + pes::runs::kHistorySince));
  }
  float DistanceToPasserSquared(uint32_t player) override {  // out of the man's list, by the passer's rank in it
    const uint32_t passer = OurPasser();
    const uint64_t list = ListOf(player);
    if (passer >= kPlayers) return 0.0f;
    const uint64_t rank = At<uint8_t>(list + pes::runs::kRanksOfMen + passer) + (passer >= kTeamSize ? kTeamSize : 0);
    return At<float>(list + 8 * rank + 4);
  }

 private:
  uint64_t Analysis() const { return At<uint64_t>(c_.match_ai + kAnalysisOfMatchAi); }
  uint64_t ListOf(uint32_t player) const {
    return Analysis() + kAnalysisNearest + (int32_t(player) < int(kPlayers) ? kAnalysisNearestBytes * uint64_t(int64_t(int32_t(player))) : 0);
  }
  int Opposite() const { return uint32_t(c_.side) <= 1 ? c_.side == 0 : 0; }
  float Forward() const { return float(At<int8_t>(team_ + pes::defence::kTeamForward)); }
  uint64_t Body(uint32_t player) { return Call<uint64_t>(s_, pes_fn_140A48A10, Main(), player); }
  float X(uint32_t player) { return At<float>(Body(player) + kBodyX); }
  uint64_t Event() { return Call<uint64_t>(s_, pes_fn_140A3E190, At<uint64_t>(c_.match_ai + kEventsOfMatchAi), 0); }
  bool Past(float a, float b, float slack) { return Call<bool>(s_, pes_fn_140A4C720, a, b, At<uint8_t>(team_ + pes::defence::kTeamForward), slack); }
  float PerFrame() { return kVelocity / Call<float>(s_, pes_fn_141E532D0); }
  Vec3 Velocity(uint32_t player) {
    const uint64_t body = Body(player);
    const float per = PerFrame();
    Vec3 out{};
    return At<Vec3>(Call<uint64_t>(s_, pes_fn_140A6C6D0, body, AddressOf(out), per));
  }
  int Motion(uint32_t player, bool with_sign) {
    const uint64_t code = Call<uint64_t>(s_, pes_fn_140A48910, Main(), player) + kMotionCode;
    return with_sign ? int(At<int8_t>(code)) : int(At<uint8_t>(code));
  }

  PesState& s_;
  const Context& c_;
  const uint64_t team_;

 public:
  uint64_t orders;  // the block the priority gate of the long ball is asked with
};

uint32_t NumberOf(uint32_t player) { return player < kPlayers ? player % kTeamSize : 0; }
constexpr Numbers kPes{};

// (the run, what the manager handed out, the team) -> a bit a man
void PostPlayMask(PesState& s) {
  const pes::StackRoom room(s, 0x98);
  const Context& c = At<Context>(s.gpr[RDX]);
  PesMatch m(s, c, s.gpr[R8]);
  s.gpr[RAX] = WhoMay(m, kPes);
}

// (the run, what the manager handed out, the man, the team) -> the worth; the run's object keeps which kind of post play it is
void PostPlayWorth(PesState& s) {
  const pes::StackRoom room(s, 0x28);
  const uint64_t run = s.gpr[RCX], ctx_at = s.gpr[RDX], team = s.gpr[R9];
  const uint32_t player = uint32_t(s.gpr[R8]);
  const Context& c = At<Context>(ctx_at);
  PesMatch asked(s, c, team), own(s, c, c.team);
  own.orders = team;
  Kind& kind = At<Kind>(run + kRunKinds + NumberOf(player));
  kind = Kind::kLayOff;
  float worth;
  if (ForACutBack(own, player, kPes)) {
    kind = Kind::kCutBack;
    worth = Nearness(asked, player);
  } else if (ForALongBall(own, player, kPes)) {
    kind = Kind::kLongBall;
    worth = Nearness(asked, player);
  } else {
    worth = LayOffWorth(asked, player, kPes);
  }
  s.set_x_f32(0, worth);
}

// (the run, what the manager handed out, the man) -> true: he stops
void PostPlayStops(PesState& s) {
  const pes::StackRoom room(s, 0x58);
  const Context& c = At<Context>(s.gpr[RDX]);
  const uint32_t player = uint32_t(s.gpr[R8]);
  PesMatch m(s, c, c.team);
  s.gpr[RAX] = Stops(m, player, kPes);
}

// The searches, each also PES's own function: (what the manager handed out, the man, the team).
void PostPlayCutBack(PesState& s) {
  const pes::StackRoom room(s, 0xd8);
  const Context& c = At<Context>(s.gpr[RCX]);
  const uint32_t player = uint32_t(s.gpr[RDX]);
  PesMatch m(s, c, c.team);
  s.gpr[RAX] = ForACutBack(m, player, kPes);
}
void PostPlayLongBall(PesState& s) {
  const pes::StackRoom room(s, 0x58);
  const Context& c = At<Context>(s.gpr[RCX]);
  const uint32_t player = uint32_t(s.gpr[RDX]);
  const uint64_t team = s.gpr[R8];
  PesMatch m(s, c, c.team);
  m.orders = team;
  s.gpr[RAX] = ForALongBall(m, player, kPes);
}
void PostPlayLayOff(PesState& s) {
  const pes::StackRoom room(s, 0x158);
  const Context& c = At<Context>(s.gpr[RCX]);
  const uint32_t player = uint32_t(s.gpr[RDX]);
  PesMatch m(s, c, s.gpr[R8]);
  s.set_x_f32(0, LayOffWorth(m, player, kPes));
}
void PostPlayNearness(PesState& s) {
  const pes::StackRoom room(s, 0x28);
  const Context& c = At<Context>(s.gpr[RCX]);
  const uint32_t player = uint32_t(s.gpr[RDX]);
  PesMatch m(s, c, c.team);
  s.set_x_f32(0, Nearness(m, player));
}

}  // namespace

PES_REPLACE_ANSWERS(140620590, PostPlayMask, 4)
PES_REPLACE_ANSWERS_A_FLOAT(14061F940, PostPlayWorth, {s.gpr[RCX] + kRunKinds, kTeamSize})
PES_REPLACE_ANSWERS(140620900, PostPlayStops, 1)
PES_REPLACE_ANSWERS(140620CA0, PostPlayCutBack, 1)
PES_REPLACE_ANSWERS(1406210E0, PostPlayLongBall, 1)
PES_REPLACE_ANSWERS_A_FLOAT(14061FA40, PostPlayLayOff)
PES_REPLACE_ANSWERS_A_FLOAT(14061F8B0, PostPlayNearness)
