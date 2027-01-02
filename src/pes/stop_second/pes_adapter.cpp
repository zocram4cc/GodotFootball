// Between PES's match and rules.hpp. Each rule is (the match's AI, the man) -> yes or no, and writes nothing but its own stack.
#include <cmath>
#include <cstdint>

#include "../defence_memory.hpp"
#include "../pes_replace.hpp"
#include "../runs/memory.hpp"
#include "../touch_memory.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X)                                                                                                             \
  X(140A627E0) X(1405969B0) X(140A580A0) X(140A401C0) X(141E532D0) X(140458740) X(1404AB8E0) X(140439EF0) X(140439FE0) X(140A92D40) \
  X(140A4C9A0) X(140A4C720) X(140A4E720) X(140596C30) X(140A714E0) X(140A6CBD0) X(141E532E0) X(140A510F0) X(140A57800) X(140A4F210) X(140439E50) X(140A3E190) X(140A62EA0) X(140A58320) X(140A76240) X(140A8F7C0) X(140A6C6D0) X(1404C8DC0) X(14043C430) X(140A6E6B0) X(140A74160) X(140A76210) X(140A90D80) X(140655660) X(140599FF0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::stop_second::Vec3;
using pes::touch::AddressOf;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

// Where the things handed to PES's functions lie on the stack, and how much stack that takes.
constexpr uint64_t kFrame = 0x200, kWordAt = 0x40, kPlaceAt = 0x60, kAdjustedAt = 0x80;
constexpr uint64_t kFieldBoxLine = 0x18, kForwardRanks = 0xB2;
constexpr uint64_t kTeamState = 0xA50C, kEventPlace = 0x50, kInfoNamedMan = 0x1C;
constexpr uint64_t kPointAt = 0xA0, kGoalAt = 0xB0, kBearingAt = 0xC0;
constexpr uint64_t kAheadAt = 0xD0, kHeadingAt = 0xE0, kMeetAt = 0xF0;

class Asked : public pes::stop_second::Match {
 public:
  Asked(PesState& s, uint64_t teams, uint32_t man) : s_(s), teams_(teams), man_(man), analysis_(At<uint64_t>(teams + pes::touch::kTeamsAnalysis)) {}

  uint32_t Man() const override { return man_; }

  float Heading() override { return At<float>(Team() + pes::touch::kTeamHeading); }
  uint8_t ForwardByte() override { return At<uint8_t>(Team() + pes::touch::kTeamForward); }
  Vec3 Ball() override { return At<Vec3>(analysis_ + pes::touch::kAnalysisBall); }
  const Vec3& Position(uint32_t player) override { return Body(player).at; }
  float Facing(uint32_t player) override { return Body(player).facing; }
  float Course(uint32_t player) override {
    constexpr float kSlowest_m_s = 0.6944444f;
    const float per_tick = kSlowest_m_s / FpsAsFloat();
    return Ask<float>(pes_fn_140458740, AddressOf(Body(player)), per_tick);
  }
  float KickBearing(uint32_t player) override {
    return At<float>(Ask<uint64_t>(pes_fn_1404AB8E0, AddressOf(Body(player)), Slot(kWordAt)));
  }
  float BearingFromBall(const Vec3& to) override {
    return Ask<float>(pes_fn_140439EF0, analysis_ + pes::touch::kAnalysisBall, AddressOf(to));
  }
  float OffsideLine(int side) override {
    return At<float>(analysis_ + pes::defence::kAnalysisOffsideLines + pes::defence::kOffsideLineBytes * uint64_t(side) + 4);
  }
  float BoxLine() override { return At<float>(At<uint64_t>(pes::touch::Main() + pes::touch::kMainField) + kFieldBoxLine); }
  uint8_t ForwardRank(uint32_t player) override {
    const uint64_t ranking = Ask<uint64_t>(pes_fn_140A714E0, analysis_, ForwardByte());
    return player < pes::stop_second::kPlayers ? At<uint8_t>(ranking + kForwardRanks + player) : 0;
  }
  float BearingBetween(uint32_t from, uint32_t to) override { return Ask<float>(pes_fn_140439FE0, analysis_, from, to); }
  float Atan2(float along_x, float along_z) override { return Ask<float>(pes_fn_140A92D40, along_x, along_z); }

  uint32_t ManOnTheBall() override { return Ask<uint32_t>(pes_fn_140A627E0, teams_, 0); }
  uint32_t SidesManOnTheBall(int side) override { return Ask<uint32_t>(pes_fn_1405969B0, teams_, side); }
  uint32_t PassedTo() override { return At<uint32_t>(analysis_ + pes::touch::kAnalysisPassedTo); }
  int ThinkState(uint32_t player) override { return Ask<int32_t>(pes_fn_140A580A0, pes::touch::InfoOf(s_, player)); }
  int RunAge() override {
    const uint64_t entry = Ask<uint64_t>(pes_fn_140A401C0, Team() + pes::runs::kTeamHistory + pes::runs::kHistoryBytes * Number(), 0);
    return int(At<uint32_t>(entry + pes::runs::kHistoryNow) - At<uint32_t>(entry + pes::runs::kHistorySince));
  }
  float FpsAsFloat() override { return Ask<float>(pes_fn_141E532D0); }

  bool IsBeyondOffsideLine(float margin) override { return Ask<bool>(pes_fn_140A4C9A0, teams_, man_, margin); }
  bool IsPast(float than_x, float x, uint8_t forward, float margin) override {
    return Ask<bool>(pes_fn_140A4C720, than_x, x, forward, margin);
  }
  bool OpponentInCone(uint32_t of, float bearing, float cone_deg, float reach_m, uint8_t flag) override {
    return Ask<bool>(pes_fn_140A4E720, teams_, of, bearing, cone_deg, reach_m, uint8_t{0}, flag, 0.0f);
  }
  Vec3 Place() override {
    Ask<void>(pes_fn_140596C30, Slot(kPlaceAt), teams_, man_);
    return At<Vec3>(Slot(kPlaceAt));
  }
  float SquaredDistance(uint32_t from, uint32_t to) override {
    const pes::touch::Ranking& nearest =
        At<pes::touch::Ranking>(analysis_ + pes::touch::kAnalysisDistances + (int32_t(from) < int32_t(pes::stop_second::kPlayers) ? int64_t(int32_t(from)) * int64_t(pes::touch::kDistancesBytes) : 0));
    return (&nearest.men[0][0])[nearest.place[to] + (to < pes::stop_second::kTeamSize ? 0 : pes::stop_second::kTeamSize)].value;
  }
  float BearingOfMen(uint32_t from, uint32_t to) override {
    const uint64_t a = AddressOf(Body(from).at);
    return Ask<float>(pes_fn_140439EF0, a, AddressOf(Body(to).at));
  }
  Vec3 AdjustedPlace() override {
    Ask<void>(pes_fn_140596C30, Slot(kPlaceAt), teams_, man_);
    Ask<void>(pes_fn_140599FF0, Slot(kAdjustedAt), teams_, man_, Slot(kPlaceAt));
    return At<Vec3>(Slot(kAdjustedAt));
  }

  uint8_t ForwardByteOf(int side) override { return At<uint8_t>(pes::touch::TeamOf(s_, side) + pes::touch::kTeamForward); }
  uint32_t ManForTheBall(int side) override { return At<uint32_t>(pes::touch::TeamOf(s_, side) + pes::touch::kTeamManForTheBall); }
  uint32_t AttackState(int side) override { return At<uint32_t>(pes::touch::TeamOf(s_, side) + kTeamState); }
  uint32_t LastEventsPlayer() override { return pes::touch::PlayerOf(s_, teams_, pes::touch::EventBack(s_, teams_, 0)); }
  pes::stop_second::Played EventAgo(int back) override {
    const pes::touch::Event& event = pes::touch::EventBack(s_, teams_, back);
    return {event.kind, event.tick, AddressOf(event)};
  }
  const Vec3& PlaceOf(const pes::stop_second::Played& played) override {
    Ask<void>(pes_fn_140A6CBD0, played.record + kEventPlace, Slot(kPointAt));
    return At<Vec3>(Slot(kPointAt));
  }
  uint32_t Tick() override { return At<uint32_t>(pes::touch::Match() + pes::touch::kMatchTick); }
  int Fps() override { return Ask<int32_t>(pes_fn_141E532E0); }
  int MotionAction(uint32_t player) override { return pes::touch::DoingOf(s_, player).action; }
  uint32_t ManNamedBy(uint32_t player) override { return At<uint32_t>(pes::touch::InfoOf(s_, player) + kInfoNamedMan); }
  int PlaceAnswer(int side, const Vec3& at, uint32_t state) override {
    return Ask<int32_t>(pes_fn_140A510F0, teams_, side, AddressOf(at), state);
  }
  const Vec3& BallRecord() override { return At<Vec3>(analysis_ + pes::touch::kAnalysisBall); }
  const Vec3& BallNow() override { return At<Vec3>(Ask<uint64_t>(pes_fn_140A57800, At<uint64_t>(pes::touch::Main() + pes::touch::kMainBall))); }
  float GoalBearing(uint8_t forward) override { return At<float>(Ask<uint64_t>(pes_fn_140A4F210, Slot(kGoalAt), forward)); }
  float BearingInTurn(const Vec3& from, const Vec3& to) override {
    return At<float>(Ask<uint64_t>(pes_fn_140439E50, Slot(kBearingAt), AddressOf(from), AddressOf(to)));
  }

  int ThinkGoing(uint32_t player) override { return Ask<int32_t>(pes_fn_140A58320, pes::touch::InfoOf(s_, player)); }
  float BearingOfAim(uint32_t player) override {
    const uint64_t body = AddressOf(Body(player));
    const uint64_t at = AddressOf(Body(player).at);
    return Ask<float>(pes_fn_140439EF0, at, Ask<uint64_t>(pes_fn_140A76240, body));
  }
  void StepAhead(uint32_t player, float heading, float length_m) override {
    At<Vec3>(Slot(kAheadAt)) = Body(player).at;
    At<float>(Slot(kHeadingAt)) = heading;
    Ask<void>(pes_fn_140A8F7C0, Slot(kAheadAt), Slot(kHeadingAt), length_m);
  }
  float Speed(uint32_t player) override {
    constexpr float kSlowest_m_s = 0.6944444f;
    const float per_tick = kSlowest_m_s / FpsAsFloat();
    const Vec3 v = At<Vec3>(Ask<uint64_t>(pes_fn_140A6C6D0, AddressOf(Body(player)), Slot(kWordAt), per_tick));
    return std::sqrt(v.y * v.y + v.x * v.x + v.z * v.z);
  }
  float PerTick(float km_h) override { return Ask<float>(pes_fn_1404C8DC0, km_h); }
  float PerTickOf(float km_h) override { return Ask<float>(pes_fn_14043C430, km_h); }
  uint8_t PathPoints(uint32_t player) override { return Ask<uint8_t>(pes_fn_140A6E6B0, AddressOf(Body(player))); }
  uint8_t PathIndex(uint32_t player) override { return Ask<uint8_t>(pes_fn_140A74160, AddressOf(Body(player))); }
  const Vec3& PathPoint(uint32_t player, uint8_t index) override {
    return At<Vec3>(Ask<uint64_t>(pes_fn_140A76210, AddressOf(Body(player)), index));
  }
  bool PathMeets(const Vec3& a, const Vec3& b, const Vec3& from, Vec3& meet) override {
    At<Vec3>(Slot(kMeetAt)) = {};
    const bool meets = Ask<bool>(pes_fn_140A90D80, Slot(kMeetAt), AddressOf(a), AddressOf(b), AddressOf(from), Slot(kAheadAt));
    meet = At<Vec3>(Slot(kMeetAt));
    return meets;
  }
  uint32_t FramesToMeeting(uint32_t player) override {
    return Ask<uint32_t>(pes_fn_140655660, teams_, player, Slot(kMeetAt), uint32_t{0}, uint8_t{0});
  }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  uint64_t Slot(uint64_t at) const { return s_.gpr[RSP] + at; }
  uint64_t Team() { return pes::touch::TeamOf(s_, Side()); }
  const pes::touch::Motion& Body(uint32_t player) { return pes::touch::MotionOf(s_, player); }

  PesState& s_;
  const uint64_t teams_;
  const uint32_t man_;
  const uint64_t analysis_;
};

template <bool (*Rule)(pes::stop_second::Match&)>
void Run(PesState& s) {
  const uint64_t teams = s.gpr[RCX], entry = s.gpr[RSP];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] = entry - kFrame;
  Asked match(s, teams, man);
  const bool yes = Rule(match);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = yes;
}

// The same for a rule that is handed a place.
template <bool (*Rule)(pes::stop_second::Match&, const Vec3&)>
void RunAt(PesState& s) {
  const uint64_t teams = s.gpr[RCX], entry = s.gpr[RSP];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  const Vec3& place = At<Vec3>(s.gpr[R8]);
  s.gpr[RSP] = entry - kFrame;
  Asked match(s, teams, man);
  const bool yes = Rule(match, place);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = yes;
}

// The cross rule is told a side.
void RunForSide(PesState& s) {
  const uint64_t teams = s.gpr[RCX], entry = s.gpr[RSP];
  const int side = int(uint32_t(s.gpr[RDX]));
  s.gpr[RSP] = entry - kFrame;
  Asked match(s, teams, pes::stop_second::kPlayers);
  const bool yes = pes::stop_second::CrossOnItsWay(match, side);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = yes;
}

}  // namespace

PES_REPLACE_ANSWERS(140694D10, Run<pes::stop_second::RunningBesideTheBall>, 1)
PES_REPLACE_ANSWERS(14068DBA0, Run<pes::stop_second::BallTurnedAwayBehindHim>, 1)
PES_REPLACE_ANSWERS(14068E300, Run<pes::stop_second::ManOnTheBallTurnsBack>, 1)
PES_REPLACE_ANSWERS(1405A4F40, RunAt<pes::stop_second::ManOnTheBallIsFree>, 1)
PES_REPLACE_ANSWERS(14068DE30, Run<pes::stop_second::TheyGoDifferentWays>, 1)
PES_REPLACE_ANSWERS(1405A4B90, RunForSide, 1)
PES_REPLACE_ANSWERS(1405A1CC0, Run<pes::stop_second::PassWouldBeCutOut>, 1)
