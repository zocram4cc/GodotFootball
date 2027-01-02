// Between PES's match and run_ways.hpp: 0x140695110, 0x1406940F0, 0x140694EE0 and 0x140599FF0.
#include <cstdint>

#include <array>
#include <bit>

#include <cmath>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "ahead.hpp"
#include "run_ways.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A48A10) X(140A63020) X(1404C8EA0) X(140596C30) X(140599FF0) X(140A92D40) X(14043A0A0) X(140A72180) \
  X(140A4C9A0) X(140A4C720) X(140A4E720) X(1405969B0) X(141E532D0) X(140458740) X(140A8F7C0) \
  X(1405997F0) X(140A48910) X(140A6E340) X(140A6C6D0) X(1415A1780) X(140599E90) X(140A76210) X(140A74160) X(140597E90) X(1405A5400) X(140597BD0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::Call;
using pes::run_ways::Numbers;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrameServed = 0x68, kFrameCross = 0x78, kFrameOpen = 0x88, kFramePlace = 0x68;  // PES's stacks below its callers'
constexpr uint64_t kAiAnalysis = 0x18, kAnalysisRanking = 0xC060, kRankOfMan = 0xB2, kAnalysisBall = 0x2482C, kAnalysisWays = 0x24C6A;
constexpr uint64_t kTeamHeading = 0x250, kTeamForward = 0x254, kTeamCoachWords = 0xB748;
constexpr uint64_t kFieldGoalAreaLine = 0x10, kFieldBoxLine = 0x18, kFieldBoxHalfWidth = 0x1C;
constexpr int kNoWord = 0x30;
constexpr float kDegreesPerRadian = 57.2957763671875f, kTwoPi = 6.2831854820251465f;

// The bearing in degrees from one place to another, 0 when they are the same.
float Bearing(PesState& s, const Vec3& from, const Vec3& to) {
  if (to.x == from.x && to.z == from.z) return 0;
  float radians = Call<float>(s, pes_fn_140A92D40, to.x - from.x, to.z - from.z);
  if (0 > radians) radians += kTwoPi;
  return radians * kDegreesPerRadian;
}
float DegreesBetween(PesState& s, float from, float to) { return std::fabs(Call<float>(s, pes_fn_14043A0A0, from, to)); }

class Runner {
 public:
  Runner(PesState& s, uint64_t ai, uint32_t man)
      : s_(s), ai_(ai), man_(man), side_(uint32_t(SideOf(man))), team_(Call<uint64_t>(s, pes_fn_140A48A30, Main(), side_)) {}

  // 0x140695110
  float RankedSquaredFromTheGoal() const {
    if (man_ >= kPlayers) return -1;  // PES says no at once
    const uint64_t rank = At<uint8_t>(team_ + kAnalysisRanking + kRankOfMan + man_) + (int32_t(man_) < kTeamSize ? 0 : kTeamSize);
    return At<float>(team_ + kAnalysisRanking + rank * 8 + 4);
  }
  bool FindsTheServer() {
    server_ = Call<uint32_t>(s_, pes_fn_140A63020, ai_, side_);
    if (server_ >= kPlayers) return false;
    motion_ = Motion(man_);
    return true;
  }
  bool IsPastTheBoxLine() const {
    const float way = float(At<int8_t>(team_ + kTeamForward));
    return way * At<Vec3>(motion_ + kMotionPosition).x > FieldAt(kFieldBoxLine);
  }
  float SquaredToTheServer() { return Call<float>(s_, pes_fn_1404C8EA0, At<uint64_t>(ai_ + kAiAnalysis), man_, server_); }
  void LooksWhereHeLeads() {
    facing_ = At<float>(Motion(server_) + kMotionFacing);
    Vec3 point, led;
    Call(s_, pes_fn_140596C30, AddressOf(point), ai_, man_);
    Call(s_, pes_fn_140599FF0, AddressOf(led), ai_, man_, AddressOf(point));
    bearing_ = Bearing(s_, At<Vec3>(Motion(server_) + kMotionPosition), led);
  }
  float DegreesTheServerIsTurnedFromIt() { return DegreesBetween(s_, facing_, bearing_); }
  bool IsThatWayAllowed() {  // OPEN what 0x140A72180 holds
    return Call<bool>(s_, pes_fn_140A72180, At<uint64_t>(ai_ + kAiAnalysis) + kAnalysisWays, bearing_);
  }

 private:
  uint64_t Motion(uint32_t man) { return Call<uint64_t>(s_, pes_fn_140A48A10, Main(), man); }

  PesState& s_;
  const uint64_t ai_;
  const uint32_t man_, side_;
  const uint64_t team_;
  uint64_t motion_ = 0;
  uint32_t server_ = kNobody;
  float facing_ = 0, bearing_ = 0;
};

class Crossed {  // the man who might go for the cross
 public:
  Crossed(PesState& s, uint64_t ai, uint32_t man)
      : s_(s), ai_(ai), man_(man), team_(Call<uint64_t>(s, pes_fn_140A48A30, Main(), SideOf(man))), way_(At<int8_t>(team_ + kTeamForward)),
        at_(At<Vec3>(Call<uint64_t>(s, pes_fn_140A48A10, Main(), man) + kMotionPosition)) {}

  float GoalAreaLine() const { return FieldAt(kFieldGoalAreaLine); }
  float GoalAreaHalfWidth() const { return FieldAt(kFieldGoalAreaHalfWidth); }
  float UpThePitch() const { return float(way_) * at_.x; }
  float Across() const { return at_.z; }
  float BallAcross() const { return Ball().z; }
  bool HasNoWordOfTheCoach() const { return At<int32_t>(team_ + kTeamCoachWords + 4 * (IsPlayer(man_) ? man_ % kTeamSize : 0)) == kNoWord; }
  bool IsTheBallOnAFlank(float metres) { return Call<bool>(s_, pes_fn_140A4C9A0, ai_, man_, metres); }  // INF
  bool IsTheBallFarEnoughUp(float metres) { return Call<bool>(s_, pes_fn_140A4C720, Ball().x, at_.x, uint8_t(way_), metres); }  // INF
  bool IsAnOpponentInTheSector(float angle, float metres) {
    return Call<bool>(s_, pes_fn_140A4E720, ai_, man_, At<float>(team_ + kTeamHeading), angle, metres, uint8_t{0}, uint8_t{1}, 0.f);
  }

 private:
  const Vec3& Ball() const { return At<Vec3>(At<uint64_t>(ai_ + kAiAnalysis) + kAnalysisBall); }

  PesState& s_;
  const uint64_t ai_;
  const uint32_t man_;
  const uint64_t team_;
  const int8_t way_;
  const Vec3& at_;
};

class Crosser {
 public:
  Crosser(PesState& s, uint64_t ai, uint32_t side) : s_(s), ai_(ai), side_(side), man_(Call<uint32_t>(s, pes_fn_1405969B0, ai, side)) {}

  bool IsFound() const { return man_ < kPlayers; }
  float NarrowestBallForACross() const { return FieldAt(kFieldBoxHalfWidth); }
  float BallAcross() const { return At<Vec3>(At<uint64_t>(ai_ + kAiAnalysis) + kAnalysisBall).z; }
  void LooksAtHisTeam() {
    heading_ = At<float>(Call<uint64_t>(s_, pes_fn_140A48A30, Main(), side_) + kTeamHeading);
    motion_ = Call<uint64_t>(s_, pes_fn_140A48A10, Main(), man_);
  }
  float DegreesHeRunsFromTheAttack() {
    constexpr float kSlowest_mPerS = 0.6944444179534912f;  // 2.5 km/h as PES has it (2.5f / 3.6f is one step above)
    const float slowest = kSlowest_mPerS / Call<float>(s_, pes_fn_141E532D0);
    return DegreesBetween(s_, heading_, Call<float>(s_, pes_fn_140458740, motion_, slowest));
  }
  float DegreesHeLooksFromTheAttack() { return DegreesBetween(s_, heading_, At<float>(motion_ + kMotionFacing)); }
  bool IsAnOpponentInTheSector(float angle, float metres) {
    return Call<bool>(s_, pes_fn_140A4E720, ai_, man_, heading_, angle, metres, uint8_t{0}, uint8_t{1}, 0.f);
  }

 private:
  PesState& s_;
  const uint64_t ai_;
  const uint32_t side_, man_;
  uint64_t motion_ = 0;
  float heading_ = 0;
};

// (what the computer's team knows, a man)
void CouldHeBeServed(PesState& s) {
  const uint64_t ai = s.gpr[RCX], entry = s.gpr[RSP];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] = entry - kFrameServed;
  Runner he(s, ai, man);
  const bool could = pes::run_ways::CouldBeServed(he, {});
  s.gpr[RSP] = entry, s.gpr[RAX] = could;
}

void MayHeGoForACross(PesState& s) {
  const uint64_t ai = s.gpr[RCX], entry = s.gpr[RSP];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] = entry - kFrameCross;
  Crossed he(s, ai, man);
  const bool may = pes::run_ways::MayGoForACross(he, {});
  s.gpr[RSP] = entry, s.gpr[RAX] = may;
}

// (what the computer's team knows, the side, strictly)
void IsHisWayOpen(PesState& s) {
  const uint64_t ai = s.gpr[RCX], entry = s.gpr[RSP];
  const uint32_t side = uint32_t(s.gpr[RDX]);
  const bool strictly = uint8_t(s.gpr[R8]) != 0;
  s.gpr[RSP] = entry - kFrameOpen;
  Crosser he(s, ai, side);
  const bool open = pes::run_ways::IsTheCrossersWayOpen(he, {}, strictly);
  s.gpr[RSP] = entry, s.gpr[RAX] = open;
}

// (room for the place, what the computer's team knows, a man, the place asked about): the place, pushed on when it is too near him.
void PlaceToRunTo(PesState& s) {
  const uint64_t out = s.gpr[RCX], ai = s.gpr[RDX], entry = s.gpr[RSP];
  const uint32_t man = uint32_t(s.gpr[R8]);
  const Vec3 asked = At<Vec3>(s.gpr[R9]);
  s.gpr[RSP] = entry - kFramePlace;
  s.wr(out, std::bit_cast<uint64_t>(std::array<float, 2>{asked.x, asked.y}), 8);
  s.wr(out + 8, std::bit_cast<uint32_t>(asked.z), 4);
  const Vec3 at = At<Vec3>(Call<uint64_t>(s, pes_fn_140A48A10, Main(), man) + kMotionPosition);
  const Vec3& ball = At<Vec3>(At<uint64_t>(ai + kAiAnalysis) + kAnalysisBall);
  const float least = pes::run_ways::LeastGap(std::sqrt(Squared(at.x - ball.x, at.z - ball.z)), {});
  const float dz = at.z - asked.z, dx = at.x - asked.x;
  const float gap = std::sqrt(dz * dz + dx * dx);
  if (!(gap > least)) {
    const uint32_t side = uint32_t(SideOf(man));
    float heading = At<float>(Call<uint64_t>(s, pes_fn_140A48A30, Main(), side) + kTeamHeading);
    const float push = std::fabs(least - gap);
    if (0 > heading) heading += 360.f;
    else if (heading >= 360.f) heading -= 360.f;
    Call(s, pes_fn_140A8F7C0, out, AddressOf(heading), push);
    const float line = FieldAt(kFieldGoalAreaLine);
    const float way = float(At<int8_t>(Call<uint64_t>(s, pes_fn_140A48A30, Main(), side) + kTeamForward));
    if (way * At<float>(out) > line) s.wr(out, std::bit_cast<uint32_t>(way * line), 4);
  }
  s.gpr[RSP] = entry, s.gpr[RAX] = out;
}

constexpr uint64_t kFrameAhead = 0x128, kMatchUnknown116C = 0x116C;
constexpr int kStateInPlay = 1, kMoveByte = 1;

// How many ticks before the man on the ball can play him.
uint32_t TicksUntilPlayed(PesState& s, uint64_t ai, uint32_t man, uint32_t passer, const Numbers& n) {
  uint32_t ticks = Call<uint32_t>(s, pes_fn_1405997F0, ai, man, passer);
  if (passer >= kPlayers || At<int32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchUnknown116C) != kStateInPlay) return ticks;
  if (Call<bool>(s, pes_fn_140A6E340, int32_t(At<int8_t>(Call<uint64_t>(s, pes_fn_140A48910, Main(), passer) + kMoveByte)))) return ticks;
  const uint64_t motion = Call<uint64_t>(s, pes_fn_140A48A10, Main(), passer);
  Vec3 target;
  Call(s, pes_fn_140596C30, AddressOf(target), ai, man);
  const Vec3& at = At<Vec3>(motion + kMotionPosition);
  if (!(Squared(at.x - target.x, at.z - target.z) > n.passer_far_squared)) return ticks;
  const float facing = At<float>(Call<uint64_t>(s, pes_fn_140A48A10, Main(), passer) + kMotionFacing);
  const float turned = DegreesBetween(s, facing, Bearing(s, at, target));
  const float share = pes::run_ways::ShareOfTheTurn(turned, n);
  const uint32_t turn = uint32_t(int64_t(Call<float>(s, pes_fn_141E532D0) * n.turn_s + 0.5f));
  return uint32_t(int64_t(float(turn) * share + float(ticks)));
}

// (what the computer's team knows, a man, his record, which pace, the most he may be short of the line or -1)
void IsHeOnsideWhenPlayed(PesState& s) {
  const Numbers n;
  const uint64_t ai = s.gpr[RCX], record = s.gpr[R8], entry = s.gpr[RSP];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  const int32_t asked = int32_t(s.gpr[R9]);
  const float most = At<float>(entry + 0x28);
  s.gpr[RSP] = entry - kFrameAhead;
  const uint32_t side = uint32_t(SideOf(man));
  const uint32_t passer = Call<uint32_t>(s, pes_fn_1405969B0, ai, side);
  const uint32_t ticks = TicksUntilPlayed(s, ai, man, passer, n);

  const uint64_t motion = Call<uint64_t>(s, pes_fn_140A48A10, Main(), man);
  const auto pace = [&](float seconds) { return n.per_m / (Call<float>(s, pes_fn_141E532D0) * seconds); };
  pes::run_ways::Paces paces;
  paces.sprint = pace(n.sprint_s), paces.run = pace(n.run_s), paces.jog = pace(n.jog_s), paces.walk = pace(n.walk_s);
  const float wanted = asked == 2 ? paces.jog : asked == 3 ? paces.run : asked == 4 ? paces.sprint : paces.walk;

  constexpr float kSlowest_mPerS = 0.6944444179534912f;  // 2.5 km/h as PES has it (2.5f / 3.6f is one step above)
  const auto going = [&](Vec3& room) {  // which way he goes; where he looks when slower than that
    const uint64_t body = Call<uint64_t>(s, pes_fn_140A48A10, Main(), man);
    const float slowest = kSlowest_mPerS / Call<float>(s, pes_fn_141E532D0);
    return Call<uint64_t>(s, pes_fn_140A6C6D0, body, AddressOf(room), slowest);
  };
  Vec3 room;
  const Vec3& velocity = At<Vec3>(going(room));
  float speed = Call<float>(s, pes_fn_1415A1780, velocity.y * velocity.y + velocity.x * velocity.x + velocity.z * velocity.z);

  const int8_t way = At<int8_t>(Call<uint64_t>(s, pes_fn_140A48A30, Main(), side) + kTeamForward);
  const float line = Call<float>(s, pes_fn_140599E90, ai, side, man, 0);
  Vec3 at = At<Vec3>(motion + kMotionPosition);
  const Vec3& heads = At<Vec3>(going(room));
  const float bearing = Bearing(s, Vec3{}, heads);
  const float attack = At<float>(Call<uint64_t>(s, pes_fn_140A48A30, Main(), side) + kTeamHeading);

  if (ticks != 0) {
    const Vec3& target = At<Vec3>(Call<uint64_t>(s, pes_fn_140A76210, record, uint8_t{0xFF}));
    const float turn = DegreesBetween(s, bearing, Bearing(s, at, target));
    speed = pes::run_ways::ShareOfSpeedKept(turn, n) * speed;
    const uint32_t longest = uint32_t(int64_t(Call<float>(s, pes_fn_141E532D0) * n.longest_s + 0.5f));
    const uint32_t steps = ticks < longest ? ticks : longest;
    uint8_t steering = Call<uint8_t>(s, pes_fn_140A74160, record);  // OPEN what it is, 0x140597E90 keeps it from tick to tick
    for (uint32_t i = 1; i <= steps; ++i) {
      float span = float(uint32_t(int64_t(Call<float>(s, pes_fn_141E532D0) * n.change_s + 0.5f)));
      float start = span;
      if (speed < paces.run && speed < paces.jog)
        start = float(uint32_t(int64_t(Call<float>(s, pes_fn_141E532D0) * n.start_s + 0.5f)));
      speed = pes::run_ways::NextSpeed(speed, wanted, paces, span, start);
      if (Call<bool>(s, pes_fn_140A4C9A0, ai, man, n.ball_flank_straight_m) && n.straight_on_deg > DegreesBetween(s, attack, bearing) &&
          i < uint32_t(int64_t(Call<float>(s, pes_fn_141E532D0) * n.straight_on_s + 0.5f))) {
        float straight = bearing;
        if (0 > straight) straight += 360.f;
        else if (straight >= 360.f) straight -= 360.f;
        Call(s, pes_fn_140A8F7C0, AddressOf(at), AddressOf(straight), speed);
      } else {
        Call(s, pes_fn_140597E90, record, speed, AddressOf(at), AddressOf(steering));
      }
    }
  }

  float margin = Call<bool>(s, pes_fn_1405A5400, ai, man) ? n.margin_m : 0.f;
  const float other = Call<float>(s, pes_fn_140597BD0, ai, man) * -1.f;
  if (!(other > margin)) margin = other;
  if (most >= 0 && std::fabs(most) > std::fabs(margin)) margin = -most;
  const bool onside = Call<bool>(s, pes_fn_140A4C720, line, at.x, uint8_t(way), margin);
  s.gpr[RSP] = entry, s.gpr[RAX] = onside;
}

}  // namespace

PES_REPLACE_ANSWERS(140695110, CouldHeBeServed, 1)
PES_REPLACE_ANSWERS(1406940F0, MayHeGoForACross, 1)
PES_REPLACE_ANSWERS(140694EE0, IsHisWayOpen, 1)
PES_REPLACE_ANSWERS(140599FF0, PlaceToRunTo, 8, {s.gpr[RCX], 12})
PES_REPLACE_ANSWERS(140594A10, IsHeOnsideWhenPlayed, 1)
