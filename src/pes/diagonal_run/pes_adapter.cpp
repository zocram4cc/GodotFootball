// The diagonal run (action 0x21) where PES asks it: what diagonal.hpp's Match asks, read out of PES's memory, and PES's nineteen functions.
#include <cmath>
#include <cstddef>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../runs/memory.hpp"
#include "diagonal.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140CA1A50) X(140A48A30) X(140A48A10) X(140A48910) X(140A489F0) X(140A489D0) X(141E532D0) X(141E5D4C0) X(1415A1780) X(1404C8DC0)    \
  X(14043C430) X(14042D470) X(140A627E0) X(140A50250) X(140A63020) X(140599D90) X(1405969B0) X(140A714E0) X(140A79640) X(140A76240)    \
  X(140439EF0) X(140439FE0) X(14043A0A0) X(14043A020) X(140A92D40) X(140439F90) X(140A71260) X(140A4C9A0) X(140A4C720) X(140A4E120)    \
  X(1405A7FE0) X(140A40000) X(140A40050) X(1405A4830) X(1406405C0) X(140593BD0) X(140A62850) X(140615770) X(140615AC0) X(140696E70)    \
  X(1406966A0) X(140A53460) X(14050F560) X(140A6E6B0) X(140A760E0) X(140458740) X(140A6C6D0) X(140A6C780) X(14046F230) X(1404AB8E0)    \
  X(140A57450) X(140A6CF70) X(140A8F7C0) X(140439E50) X(140A90BE0) X(140A544D0) X(140A64030) X(140A63950) X(1405C0F00) X(1405A3080)    \
  X(140A58320) X(140A580A0) X(14124DAD0) X(14059A1F0) X(140596C30) X(140A4F230) X(140A401C0) X(140A6E340) X(140695310) X(140695550)    \
  X(140A4E720) X(140A53DA0) X(140A4FEA0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::Vec3;
using pes::runs::Context;
using namespace pes::diagonal_run;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kMatchMain = 0x1436F3DC8;
constexpr uint64_t kMainBallPath = 0x40, kMainRules = 0x270, kMainPitch = 0x2AA8, kPlayingRulesAt = 0x116C, kOnPitch = 0x1748;
constexpr uint64_t kAnalysisOfMatchAi = 0x18, kBall = 0x2482C, kBallHolder = 0x2483C, kFlaggedAt = 0x24D38, kFlaggedMen = 0x24D44,
                   kBearings = 0x23F7C, kNearest = 0x22E4C, kNearestBytes = 0xC8, kNearestSideBytes = 0x58, kLines = 0x3C, kLines44 = 0x44,
                   kLineBytes = 0x14;
constexpr uint64_t kTeamsMan = 0x78, kForward = 0x250, kDirection = 0x254, kFlag255 = 0x255, kNotes = 0x288, kNoteBytes = 0x40,
                   kTeamC48 = 0xC48, kPlaces = 0x48F4, kPlaceBytes = 12, kRoles = 0x4C00, kOtherMan = 0x4B40, kHeldBack = 0x8C1F,
                   kWide = 0xB6E0, kConcept = 0xB748;
constexpr uint64_t kBodyPlace = 0x55C, kBodyFacing = 0x554, kBody5D8 = 0x5D8, kRecordWord = 0x08;
constexpr int kWeightsRow = 0xBD, kOrderAsked = 10;
// Where the buffers a callee wants lie in the frame of the function at work.
constexpr uint64_t kVelocityAt = 0x20, kPointAt = 0x40, kAngleAt = 0x50, kOutAt = 0x60, kCandidatesAt = 0x80, kCounts = 0xB0;
constexpr uint8_t kNoRank = 0x0A;

// What each function takes of the stack: the registers it saves and its own room.
constexpr uint64_t FrameBytes(Rule rule) {
  switch (rule) {
    case Rule::kStops: return 0x28;
    case Rule::kChoose: return 0x78;
    case Rule::kWorth: return 0x158;
    case Rule::kAlreadyThere: return 0xD8;
    case Rule::kCanBeServed: return 0x58;
    case Rule::kInside: return 0x48;
    case Rule::kCross: return 0x88;
    case Rule::kHolder: return 0x28;
    case Rule::kFirstSearch: return 0x88;
    case Rule::kSecondSearch: return 0x238;
    case Rule::kCrowded: return 0xB8;
    case Rule::kSeen: return 0x88;
    case Rule::kOpen: return 0xC8;
    case Rule::kLeaveSecondLine: return 0x58;
    case Rule::kSide: return 0x78;
    case Rule::kByTheBall: return 0xA8;
    case Rule::kWhereTo: return 0xF8;
    case Rule::kOver: return 0x98;
  }
  return 0;
}

class PesMatch : public Match {
 public:
  PesMatch(PesState& s, uint64_t match_ai, const Context* c = nullptr, uint64_t given = 0)
      : s_(s), c_(c), match_ai_(match_ai), given_(given ? given : c ? c->team : 0) {}

  void Enter(Rule rule) override { s_.gpr[RSP] -= 8 + FrameBytes(rule); }
  void Leave(Rule rule) override { s_.gpr[RSP] += 8 + FrameBytes(rule); }

  bool SwitchedOn(int which) override { return Ask<bool>(pes_fn_140CA1A50, which); }
  int PlayingRules() override { return At<int32_t>(At<uint64_t>(Main() + kMainRules) + kPlayingRulesAt); }
  bool OnThePitch(uint32_t man) override { return (uint32_t(man) <= 21 && At<uint8_t>(At<uint64_t>(Main() + kMainRules) + kOnPitch + man) != 0); }
  const Pitch& ThePitch() override { return At<Pitch>(At<uint64_t>(Main() + kMainPitch)); }
  float FramesPerSecond() override { return Ask<float>(pes_fn_141E532D0); }
  float Speed(float kmh) override { return Ask<float>(pes_fn_1404C8DC0, kmh); }
  float Pace(float kmh) override { return Ask<float>(pes_fn_14043C430, kmh); }
  float EventSpeed(float speed) override { return Ask<float>(pes_fn_14042D470, speed); }
  float Root(float squared) override { return Ask<float>(pes_fn_1415A1780, squared); }

  int Side() override { return c_->side; }
  uint32_t Reference() override { return c_->reference; }
  uint32_t StateNow(int slot) override { return At<uint32_t>(c_->team + pes::runs::kTeamStates + 4 * slot); }
  uint32_t GivenState(int slot) override { return At<uint32_t>(given_ + pes::runs::kTeamStates + 4 * slot); }
  uint32_t State(int side, int slot) override { return At<uint32_t>(Block(side) + pes::runs::kTeamStates + 4 * slot); }
  int RoleNow(int slot) override { return At<int32_t>(c_->team + kRoles + 4 * slot); }
  uint32_t OtherMan() override { return At<uint32_t>(c_->team + kOtherMan); }
  bool HeldBack(int slot) override { return At<uint8_t>(c_->team + kHeldBack + slot) != 0; }
  bool Flag255(int side) override { return At<uint8_t>(Block(side) + kFlag255) != 0; }
  bool EverybodyWide(int side) override { return At<uint8_t>(Block(side) + kWide) != 0; }
  float Forward_deg(int side) override { return At<float>(Block(side) + kForward); }
  uint8_t Direction(int side) override { return At<uint8_t>(Block(side) + kDirection); }
  float HandedForward_deg() override { return At<float>(c_->team + kForward); }
  uint8_t HandedDirection() override { return At<uint8_t>(c_->team + kDirection); }
  uint8_t GivenDirection() override { return At<uint8_t>(given_ + kDirection); }
  int Role(int side, int slot) override { return At<int32_t>(Block(side) + kRoles + 4 * slot); }
  uint32_t Concept(int side, int slot) override { return At<uint32_t>(Block(side) + kConcept + 4 * slot); }
  uint8_t NoteKind(int side, int slot) override { return At<uint8_t>(Block(side) + kNotes + kNoteBytes * slot); }
  Vec3 PlaceOf(int side, int slot) override { return At<Vec3>(Block(side) + kPlaces + kPlaceBytes * slot); }
  uint32_t TeamsMan(int side) override { return At<uint32_t>(Block(side) + kTeamsMan); }
  uint32_t FramesInAction(int side, int slot) override {
    const uint64_t history = Block(side) + pes::runs::kTeamHistory + pes::runs::kHistoryBytes * slot;
    const uint64_t entry = Ask<uint64_t>(pes_fn_140A401C0, history, 0);
    return At<uint32_t>(entry + pes::runs::kHistoryNow) - At<uint32_t>(entry + pes::runs::kHistorySince);
  }

  uint32_t ManWithBall() override { return Ask<uint32_t>(pes_fn_140A627E0, match_ai_, 0); }
  int SideHasBallValue(int side) override { return Ask<int32_t>(pes_fn_140A50250, match_ai_, side, 0); }
  bool SideHasBall(int side) override { return SideHasBallValue(side) != 0; }
  uint32_t AskedHolder(int side) override { return Ask<uint32_t>(pes_fn_140A63020, match_ai_, side); }
  void AskOfSide(int side) override { Ask<void>(pes_fn_140599D90, match_ai_, side); }
  int Mate(int side) override { return Ask<int32_t>(pes_fn_1405969B0, match_ai_, side); }
  uint32_t AnalysisHolder() override { return At<uint32_t>(Analysis() + kBallHolder); }
  Vec3 Body(uint32_t man) override { return At<Vec3>(BodyOf(man) + kBodyPlace); }
  float Facing_deg(uint32_t man) override { return At<float>(BodyOf(man) + kBodyFacing); }
  uint32_t Body5D8(uint32_t man) override { return At<uint32_t>(BodyOf(man) + kBody5D8); }
  uint8_t Position(uint32_t man) override { return At<uint8_t>(Record(man) + 1); }
  bool RecordBit(uint32_t man, int bit) override { return At<uint64_t>(Record(man) + kRecordWord) >> bit & 1; }
  bool PositionLeftAlone(uint8_t position) override { return Ask<bool>(pes_fn_140A6E340, int32_t(int8_t(position))); }
  int Grade(uint32_t man) override { return Ask<int32_t>(pes_fn_140A58320, Data(man)); }
  int PlayingPosition(uint32_t man) override { return Ask<int32_t>(pes_fn_140A580A0, Data(man)); }
  uint8_t Foot(uint32_t man) override { return At<uint8_t>(Ask<uint64_t>(pes_fn_14124DAD0, Data(man)) + 0x34); }
  uint8_t TeamState() override {
    const uint64_t out = Stack(kPointAt), more = Stack(kOutAt);
    At<uint8_t>(out) = 0;
    At<uint32_t>(more) = 0;
    Ask<void>(pes_fn_140A4F230, match_ai_, out, more);
    return At<uint8_t>(out);
  }
  bool SpecialData(uint32_t man) override { return Ask<bool>(pes_fn_14050F560, Data(man)); }
  bool Barred(uint32_t man) override { return Ask<bool>(pes_fn_140A53460, match_ai_, man); }
  int Running(uint32_t man) override { return Ask<uint8_t>(pes_fn_140A6E6B0, BodyOf(man)); }
  float Room(uint32_t man) override {
    const uint64_t body = BodyOf(man);
    return Ask<float>(pes_fn_140A760E0, body, body + kBodyPlace);
  }
  float MovingTo_deg(uint32_t man, float ahead) override { return Ask<float>(pes_fn_140458740, BodyOf(man), ahead); }
  Vec3 VelocityAhead(uint32_t man) override {
    const uint64_t body = BodyOf(man);
    const float ahead = Numbers::kAhead / FramesPerSecond();
    return At<Vec3>(Ask<uint64_t>(pes_fn_140A6C6D0, body, Stack(kVelocityAt), ahead));
  }
  Vec3 VelocityOnBall(uint32_t man) override {
    const uint64_t body = BodyOf(man);
    const float ahead = Numbers::kAhead / FramesPerSecond();
    Ask<void>(pes_fn_140A6C780, body, Stack(kVelocityAt), ahead);
    return At<Vec3>(Stack(kVelocityAt));
  }
  float Heading_deg(const Vec3& v) override {
    Ask<void>(pes_fn_14046F230, Put(kPointAt, v), Stack(kAngleAt));
    return At<float>(Stack(kAngleAt));
  }
  float TurnFromHeading_deg(float from, float heading) override { return Ask<float>(pes_fn_14043A020, from, Put(kAngleAt, heading)); }
  float HeadOfBody_deg(uint32_t man) override { return At<float>(Ask<uint64_t>(pes_fn_1404AB8E0, BodyOf(man), Stack(kOutAt))); }
  float TargetZ(uint32_t man) override { return At<float>(Ask<uint64_t>(pes_fn_140A76240, BodyOf(man)) + 8); }
  float BearingToTarget_deg(uint32_t man) override {
    const uint64_t body = BodyOf(man);
    const uint64_t target = Ask<uint64_t>(pes_fn_140A76240, body);
    return Ask<float>(pes_fn_140439EF0, body + kBodyPlace, target);
  }
  float BearingFrom_deg(uint32_t from, const Vec3& to) override {
    const uint64_t body = BodyOf(from);
    return Ask<float>(pes_fn_140439EF0, body + kBodyPlace, Put(kPointAt, to));
  }
  float BearingBetween_deg(uint32_t from, uint32_t to) override { return Ask<float>(pes_fn_140439FE0, Analysis(), from, to); }
  float Turn_deg(float from, float to) override { return Ask<float>(pes_fn_14043A0A0, from, to); }
  float Arctangent(float y, float x) override { return Ask<float>(pes_fn_140A92D40, y, x); }
  bool Beyond(uint32_t man, float margin) override { return Ask<bool>(pes_fn_140A4C9A0, match_ai_, man, margin); }
  bool Ahead(float of, float than, uint8_t direction, float margin) override { return Ask<bool>(pes_fn_140A4C720, of, than, direction, margin); }
  uint32_t FramesSince(uint32_t man, uint32_t action) override { return Ask<uint32_t>(pes_fn_140A4E120, match_ai_, man, action); }
  bool Busy(uint32_t man) override { return Ask<bool>(pes_fn_1405A7FE0, match_ai_, man, 1); }
  bool MayTake(uint32_t state, uint32_t man) override { return Ask<bool>(pes_fn_140A40000, state, Numbers::kDiagonal, man, given_); }
  int Freedom(uint32_t state) override { return Ask<int32_t>(pes_fn_140A40050, state); }
  bool Called(uint32_t man) override { return Ask<bool>(pes_fn_1405A4830, match_ai_, man, 0, 1); }
  bool CalledAtAll(uint32_t man) override { return Ask<bool>(pes_fn_1406405C0, match_ai_, Block(c_->side) + kTeamC48, man, 1); }
  bool Flagged(int slot) override { return At<uint8_t>(Analysis() + kFlaggedAt) != 0 && (At<uint32_t>(Analysis() + kFlaggedMen) >> slot & 1); }
  bool Flag593(uint32_t man) override { return Ask<bool>(pes_fn_140593BD0, match_ai_, man); }
  uint32_t Marker(uint32_t man) override { return Ask<uint32_t>(pes_fn_140A62850, match_ai_, man); }
  bool FirstFits(uint32_t man) override { return Ask<bool>(pes_fn_140615770, ContextAt(), man); }
  bool SecondFits(uint32_t man) override { return Ask<bool>(pes_fn_140615AC0, ContextAt(), man); }
  bool OverAnyway(uint32_t man) override { return Ask<bool>(pes_fn_140696E70, match_ai_, man); }
  bool Point(uint32_t man, Vec3& to) override {
    const uint64_t at = Put(kVelocityAt, to);
    const bool yes = Ask<bool>(pes_fn_1406966A0, match_ai_, man, at);
    to = At<Vec3>(at);
    return yes;
  }
  bool OwnSpotTaken(uint32_t man) override {
    const uint64_t spot = Stack(kPointAt);
    Ask<void>(pes_fn_140596C30, spot, match_ai_, man);
    return Ask<float>(pes_fn_14059A1F0, match_ai_, man, spot) > Numbers::kOwnSpotClaim;
  }
  bool ProbeOwnSpot(uint32_t man) override {
    const Vec3 spot = At<Vec3>(Stack(kPointAt)), body = Body(man);  // the spot OwnSpotTaken left
    float bearing = 0.0f;
    if (spot.z != body.z || spot.x != body.x) {
      bearing = Arctangent(spot.x - body.x, spot.z - body.z);
      if (0.0f > bearing) bearing += 6.28318548f;
      bearing *= 57.2957764f;
    }
    return Probe(man, bearing, Numbers::kWideCone, Numbers::kWideRun, 0, 0);
  }
  bool Probe(uint32_t man, float bearing, float length, float width, uint8_t a, uint8_t b) override {
    return Ask<bool>(pes_fn_140A4E720, match_ai_, man, bearing, length, width, a, b, 0.0f);
  }
  bool Lane(uint32_t man, const Vec3& from, float bearing, float length, float width) override {
    return Ask<bool>(pes_fn_140A53DA0, match_ai_, man, Put(kPointAt, from), bearing, length, width, 0.0f);
  }
  bool Blocked(int side, const Vec3& from, float bearing, float length, float width) override {
    return Ask<bool>(pes_fn_140A4FEA0, match_ai_, side, Put(kPointAt, from), bearing, length, width, 0.0f, 1);
  }
  Vec3 BallPlace() override { return At<Vec3>(Analysis() + kBall); }
  float Line(int side) override { return At<float>(Analysis() + kLines + kLineBytes * uint64_t(side)); }
  float LineAt44(int side) override { return At<float>(Analysis() + kLines44 + kLineBytes * uint64_t(side)); }
  float OwnBearing(int direction, uint32_t man) override { return Ask<float>(pes_fn_140439F90, Analysis(), direction, man); }
  float AdjustSide(uint32_t man, float side) override {
    const uint64_t at = Put(kOutAt, side);
    Ask<void>(pes_fn_140695310, match_ai_, man, at);
    Ask<void>(pes_fn_140695550, match_ai_, man, at);
    return At<float>(at);
  }
  float BearingByAnalysis(int direction, uint32_t man) override {
    return At<float>(Ask<uint64_t>(pes_fn_140A71260, Analysis(), direction) + 4 * uint64_t(man));
  }
  float BearingTable(uint32_t from, uint32_t to) override { return At<float>(Analysis() + kBearings + 4 * (uint64_t(from) * 22 + to)); }
  float MeasureFrom(uint32_t of, int other) override { return pes::runs::MeasureOf(NearestOf(of), uint32_t(other)); }
  float NearestOpponent(uint32_t man, int group) override { return At<float>(NearestOf(man) + kNearestSideBytes * group + 4); }
  bool CalledNear(uint32_t man, int group, uint32_t& found) override {
    const uint64_t near = NearestOf(man);
    for (int k = 0; k < 11; ++k) {
      const uint64_t entry = near + 8 * (group * 11 + k);
      const uint32_t other = At<uint32_t>(entry);
      if (other <= 21 && Ask<bool>(pes_fn_1405A4830, match_ai_, other, 1, 1)) {
        found = At<uint32_t>(entry);
        return true;
      }
    }
    return false;
  }
  uint32_t Candidate(uint8_t direction, int k) override {
    const uint64_t list = Ask<uint64_t>(pes_fn_140A714E0, Analysis(), direction);
    return At<uint32_t>(Entry(list, k));
  }
  void StartCandidates() override {
    const uint64_t at = Stack(kCandidatesAt);
    for (int k = 0; k < 22; ++k) At<uint64_t>(at + 8 * k) = 0xFF;
    for (int side = 0; side < 2; ++side) At<uint8_t>(at + kCounts + side) = 0;
    for (int k = 0; k < 22; ++k) At<uint8_t>(at + pes::runs::kRanksOfMen + k) = kNoRank;
  }
  float CandidateMeasure(uint8_t direction, uint32_t man) override {
    return pes::runs::MeasureOf(Ask<uint64_t>(pes_fn_140A714E0, Analysis(), direction), man);
  }
  void NoteCandidate(int group, int count, uint32_t man, float measure) override {
    const uint64_t at = Stack(kCandidatesAt);
    At<pes::runs::Ranked>(at + 8 * (group * 11 + count)) = {man, measure};
    At<uint8_t>(at + kCounts + group) = uint8_t(count + 1);
  }
  void SortCandidates() override { Ask<void>(pes_fn_140A79640, Stack(kCandidatesAt), 0); }
  uint32_t Sorted(int k) override { return At<uint32_t>(Entry(Stack(kCandidatesAt), k)); }
  const Weights& TheWeights() override { return At<Weights>(Ask<uint64_t>(pes_fn_141E5D4C0, c_->registry, kWeightsRow)); }
  Vec3 BallPlaceSoon() override {
    const int32_t frames = int32_t(int64_t(FramesPerSecond() * Numbers::kBallFlight_s + 0.5f));
    return At<Vec3>(Ask<uint64_t>(pes_fn_140A6CF70, At<uint64_t>(Main() + kMainBallPath), int64_t(frames)));
  }
  float BallTravel_deg() override {
    const uint64_t velocity = Ask<uint64_t>(pes_fn_140A57450, At<uint64_t>(Main() + kMainBallPath), Stack(kVelocityAt), 0);
    return At<float>(Ask<uint64_t>(pes_fn_14046F230, velocity, Stack(kAngleAt)));
  }
  uint64_t bearing_slot = 0;  // where the next Move's angle is to lie
  void Move(Vec3& point, float bearing_deg, float by) override {
    const uint64_t at = Put(kPointAt, point);
    const uint64_t angle = bearing_slot != 0 ? bearing_slot : Put(kAngleAt, bearing_deg);
    if (bearing_slot != 0) At<float>(angle) = bearing_deg, bearing_slot = 0;
    Ask<void>(pes_fn_140A8F7C0, at, angle, by);
    point = At<Vec3>(at);
  }
  float BearingOfPoint(const Vec3& point, const Vec3& from) override {
    Ask<void>(pes_fn_140439E50, Stack(kAngleAt), Put(kPointAt, point), Put(kOutAt, from));
    return At<float>(Stack(kAngleAt));
  }
  bool CrossLine(const Vec3& from, const Vec3& to, float line, float& part) override {
    const bool crosses = Ask<bool>(pes_fn_140A90BE0, Stack(kAngleAt), Put(kOutAt, from), Put(kPointAt, to), line);
    if (crosses) part = At<float>(Stack(kAngleAt));
    return crosses;
  }
  void KeepOnPitch(Vec3& point) override {
    const uint64_t at = Put(kPointAt, point);
    Ask<void>(pes_fn_140A544D0, At<uint64_t>(Main() + kMainPitch), at, 0.0f, 0.0f);
    point = At<Vec3>(at);
  }
  bool ThrowLike(uint32_t man, int what) override {
    const uint64_t side = Ask<uint64_t>(pes_fn_140A489D0, Main(), c_->side);
    return Ask<bool>(pes_fn_140A64030, man, what, side, c_->team);
  }
  bool ByTeamOrder(int side, uint32_t man) override { return Ask<bool>(pes_fn_140A63950, match_ai_, side, kOrderAsked, man); }
  bool Listening(uint32_t man) override { return Ask<bool>(pes_fn_1405C0F00, match_ai_, man, Numbers::kDiagonal); }
  bool Unsafe(uint32_t man, const Vec3& to) override { return Ask<bool>(pes_fn_1405A3080, match_ai_, man, Put(kOutAt + 0x10, to), 0, 1); }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return pes::CallFromPesFrame<Result>(s_, function, arguments...);
  }
  static uint64_t Main() { return At<uint64_t>(kMatchMain); }
  uint64_t Analysis() const { return At<uint64_t>(match_ai_ + kAnalysisOfMatchAi); }
  uint64_t ContextAt() const { return reinterpret_cast<uint64_t>(c_); }
  uint64_t Block(int side) { return Ask<uint64_t>(pes_fn_140A48A30, Main(), side); }
  uint64_t BodyOf(uint32_t man) { return Ask<uint64_t>(pes_fn_140A48A10, Main(), man); }
  uint64_t Record(uint32_t man) { return Ask<uint64_t>(pes_fn_140A48910, Main(), man); }
  uint64_t Data(uint32_t man) { return Ask<uint64_t>(pes_fn_140A489F0, Main(), man); }
  uint64_t NearestOf(uint32_t man) const { return Analysis() + kNearest + (int32_t(man) < 22 ? kNearestBytes * uint64_t(int64_t(int32_t(man))) : 0); }
  uint64_t Entry(uint64_t list, int k) const { return uint32_t(c_->side) < 2 ? list + 8 * (c_->side * 11 + k) : list; }
  uint64_t Stack(uint64_t at) const { return s_.gpr[RSP] + at; }
  template <typename T>
  uint64_t Put(uint64_t at, const T& value) {
    At<T>(Stack(at)) = value;
    return Stack(at);
  }

  PesState& s_;
  const Context* c_;
  uint64_t match_ai_, given_;
};

const Context& ContextIn(uint64_t at) { return At<Context>(at); }

// A function of PES's is entered with its return address on the stack; the rules count from the stack of the caller at its call.
struct Called {
  PesState& s;
  explicit Called(PesState& s) : s(s) { s.gpr[RSP] += 8; }
  ~Called() { s.gpr[RSP] -= 8; }
};

void DiagonalStops(PesState& s) {
  const Context& c = ContextIn(s.gpr[RDX]);
  const uint32_t man = uint32_t(s.gpr[R8]);
  Called called(s);
  PesMatch m(s, c.match_ai, &c);
  s.gpr[RAX] = Stops(m, man);
}

void DiagonalChoose(PesState& s) {
  Runners& runners = At<Runners>(s.gpr[RCX]);
  const Context& c = ContextIn(s.gpr[RDX]);
  const uint64_t team = s.gpr[R8];
  Called called(s);
  PesMatch m(s, c.match_ai, &c, team);
  s.gpr[RAX] = Choose(m, runners);
}

void DiagonalWorth(PesState& s) {
  Runners& runners = At<Runners>(s.gpr[RCX]);
  const Context& c = ContextIn(s.gpr[RDX]);
  const uint32_t man = uint32_t(s.gpr[R8]);
  const uint64_t team = s.gpr[R9];
  Called called(s);
  PesMatch m(s, c.match_ai, &c, team);
  const float worth = Worth(m, runners, man);
  s.xmm[0][0] = std::bit_cast<uint32_t>(worth);
  s.xmm[0][1] = 0;
}

void DiagonalNotedPoint(PesState& s) {
  const Runners& runners = At<Runners>(s.gpr[RCX]);
  const uint64_t to = s.gpr[RDX];
  At<Vec3>(to) = NotedPoint(runners, uint32_t(s.gpr[R9]));
  s.gpr[RAX] = to;
}

// (context, man), answered yes or no.
template <bool (*Rule_)(Match&, uint32_t)>
void OfContext(PesState& s) {
  const Context& c = ContextIn(s.gpr[RCX]);
  const uint32_t man = uint32_t(s.gpr[RDX]);
  Called called(s);
  PesMatch m(s, c.match_ai, &c);
  s.gpr[RAX] = Rule_(m, man);
}

// (match AI, man), answered yes or no.
template <bool (*Rule_)(Match&, uint32_t)>
void OfMatch(PesState& s) {
  const uint64_t match_ai = s.gpr[RCX];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  Called called(s);
  PesMatch m(s, match_ai);
  s.gpr[RAX] = Rule_(m, man);
}

void DiagonalCross(PesState& s) {
  const Context& c = ContextIn(s.gpr[RCX]);
  Called called(s);
  PesMatch m(s, c.match_ai, &c);
  s.gpr[RAX] = CrossComing(m);
}

void DiagonalHolder(PesState& s) {
  const Context& c = ContextIn(s.gpr[RCX]);
  Called called(s);
  PesMatch m(s, c.match_ai, &c);
  s.gpr[RAX] = Holder(m);
}

void DiagonalFirstSearch(PesState& s) {
  Runners& runners = At<Runners>(s.gpr[RCX]);
  const Context& c = ContextIn(s.gpr[RDX]);
  const uint64_t team = s.gpr[R8];
  uint32_t& found = At<uint32_t>(s.gpr[R9]);
  Called called(s);
  PesMatch m(s, c.match_ai, &c, team);
  s.gpr[RAX] = FirstSearch(m, runners, found);
}

void DiagonalSecondSearch(PesState& s) {
  const Context& c = ContextIn(s.gpr[RDX]);
  const uint64_t team = s.gpr[R8];
  uint32_t& found = At<uint32_t>(s.gpr[R9]);
  Called called(s);
  PesMatch m(s, c.match_ai, &c, team);
  s.gpr[RAX] = SecondSearch(m, found);
}

void DiagonalSide(PesState& s) {
  const uint64_t match_ai = s.gpr[RCX];
  const Weights& weights = At<Weights>(s.gpr[RDX]);
  const uint32_t man = uint32_t(s.gpr[R8]);
  Called called(s);
  PesMatch m(s, match_ai);
  const float side = SideToRunTo(m, weights, man);
  s.xmm[0][0] = std::bit_cast<uint32_t>(side);
  s.xmm[0][1] = 0;
}

void DiagonalWhereTo(PesState& s) {
  const uint64_t to = s.gpr[RCX], match_ai = s.gpr[RDX];
  const Weights& weights = At<Weights>(s.gpr[R8]);
  const uint32_t man = uint32_t(s.gpr[R9]);
  const Vec3 from = At<Vec3>(At<uint64_t>(s.gpr[RSP] + 0x28));
  const float side = At<float>(s.gpr[RSP] + 0x30);
  const uint64_t entry = s.gpr[RSP];  // before Called moves it
  Called called(s);
  PesMatch m(s, match_ai);
  // PES saves two registers in the first two argument slots and turns the run's direction in the sixth, once read.
  At<uint64_t>(entry + 0x08) = s.gpr[12];
  At<uint64_t>(entry + 0x10) = s.gpr[15];
  m.bearing_slot = entry + 0x30;
  Vec3 where;
  WhereTo(m, where, weights, man, from, side);
  At<Vec3>(to) = where;
  s.gpr[RAX] = to;
}

}  // namespace

PES_REPLACE_ANSWERS(140615090, DiagonalStops, 1)
PES_REPLACE_ANSWERS(140614290, DiagonalChoose, 4, {s.gpr[RCX] + 0x288, 0x14})
PES_REPLACE_ANSWERS(140612CF0, DiagonalNotedPoint, 8, {s.gpr[RDX], 12})
PES_REPLACE_ANSWERS_A_FLOAT(140613910, DiagonalWorth, {s.gpr[RCX] + 0xE5, 11})
PES_REPLACE_ANSWERS(140615380, OfContext<AlreadyThere>, 1)
PES_REPLACE_ANSWERS(140615180, OfContext<CanBeServed>, 1)
PES_REPLACE_ANSWERS(1406134C0, OfContext<InsideOfTheBall>, 1)
PES_REPLACE_ANSWERS(140613620, DiagonalCross, 1)
PES_REPLACE_ANSWERS(1406138B0, DiagonalHolder, 4)
PES_REPLACE_ANSWERS(140614610, DiagonalFirstSearch, 1, {s.gpr[R9], 4}, {s.gpr[RCX] + 0x290, 12})
PES_REPLACE_ANSWERS(140614810, DiagonalSecondSearch, 1, {s.gpr[R9], 4})
PES_REPLACE_ANSWERS(140617480, OfContext<Crowded>, 1)
PES_REPLACE_ANSWERS(140612D70, OfContext<Seen>, 1)
PES_REPLACE_ANSWERS(140612FC0, OfContext<WayOpen>, 1)
PES_REPLACE_ANSWERS(1406171C0, OfContext<MayLeaveSecondLine>, 1)
PES_REPLACE_ANSWERS_A_FLOAT(1406962C0, DiagonalSide)
PES_REPLACE_ANSWERS(140696BA0, OfMatch<ByTheBall>, 1)
PES_REPLACE_ANSWERS(140695D60, DiagonalWhereTo, 8, {s.gpr[RCX], 12}, {s.gpr[RSP] + 0x08, 16}, {s.gpr[RSP] + 0x30, 4})
PES_REPLACE_ANSWERS(140695800, OfMatch<Over>, 1)
