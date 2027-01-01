// Between PES's match and run_ways.hpp: 0x140695110, 0x1406940F0, 0x140694EE0 and 0x140599FF0.
#include <cstdint>

#include <array>
#include <bit>

#include <cmath>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "run_ways.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A48A10) X(140A63020) X(1404C8EA0) X(140596C30) X(140599FF0) X(140A92D40) X(14043A0A0) X(140A72180) \
  X(140A4C9A0) X(140A4C720) X(140A4E720) X(1405969B0) X(141E532D0) X(140458740) X(140A8F7C0)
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
constexpr uint64_t kFieldGoalAreaLine = 0x10, kFieldBoxLine = 0x18, kFieldUnknown1C = 0x1C;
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
  float NarrowestBallForACross() const { return FieldAt(kFieldUnknown1C); }
  float BallAcross() const { return At<Vec3>(At<uint64_t>(ai_ + kAiAnalysis) + kAnalysisBall).z; }
  void LooksAtHisTeam() {
    heading_ = At<float>(Call<uint64_t>(s_, pes_fn_140A48A30, Main(), side_) + kTeamHeading);
    motion_ = Call<uint64_t>(s_, pes_fn_140A48A10, Main(), man_);
  }
  float DegreesHeRunsFromTheAttack() {
    constexpr float kSlowest_mPerS = 2.5f / 3.6f;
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

}  // namespace

PES_REPLACE_ANSWERS(140695110, CouldHeBeServed, 1)
PES_REPLACE_ANSWERS(1406940F0, MayHeGoForACross, 1)
PES_REPLACE_ANSWERS(140694EE0, IsHisWayOpen, 1)
PES_REPLACE_ANSWERS(140599FF0, PlaceToRunTo, 8, {s.gpr[RCX], 12})
