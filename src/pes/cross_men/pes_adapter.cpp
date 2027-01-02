// Between PES's match and men.hpp. What the rules ask that PES answers with a function of its own is asked of that function; what it writes for its caller
// here goes into this frame of the stack.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "men.hpp"

#define PES_FUNCTIONS(X)                                                                                                             \
  X(140A627E0) X(140A48A30) X(140A48A10) X(140A489F0) X(140A48910) X(140A489D0) X(1405969B0) X(140A63950) X(140A42210) X(140A61E00) \
  X(140A64230) X(140A6DEF0) X(140A6DF00) X(140642D00) X(140643A30) X(1405A8290) X(140643F50) X(140645BA0) X(140A4C9A0) X(1405A4830) \
  X(1405A4790) X(1405AAF00) X(140A4C720) X(140A714A0) X(140A714E0) X(1408C51F0) X(1404C8EA0) X(14043A0A0) X(140599E90) X(140A76240) \
  X(140A580A0) X(140A8F7C0) X(140A6E6B0) X(140A76210) X(140A90D80) X(140A4DB20) X(140A53D30)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::cross_men::kStock;
using pes::cross_men::kTeam;
using pes::cross_men::Ranked;
using pes::cross_men::Ranking;
using pes::cross_men::Vec3;
using pes::touch::Main;
namespace touch = pes::touch;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

constexpr uint64_t kTeamsAnalysis = 0x18;
constexpr uint64_t kAnalysisBall = 0x2482C, kAnalysisNextOnBall = 0x2483C, kAnalysisDepth = 0x247BE, kAnalysisLine44 = 0x44, kAnalysisSideBytes = 20;
constexpr uint64_t kAnalysisFromMan = 0x22E4C, kAnalysisRankDistance = 0x24710, kAnalysisDirections = 0x23F7C, kAnalysisStick = 0x247D4;
constexpr uint64_t kMatchControllers = 0x180, kControllerBytes = 0x74, kControllerMan = 0x20, kControllerComputer = 0x0D;
constexpr uint64_t kMatchOnPitch = 0x1748;
constexpr uint64_t kTeamMan78 = 0x78, kTeamHeading = 0x250, kTeamForward = 0x254, kTeamPlan = 0xC48, kTeamPosition = 0x4C00, kTeamValues = 0x8E08,
                   kTeamRole = 0xA2A0, kTeamFourMen = 0xB8A2, kTeamCrossSetting = 0xB8A4;
constexpr uint64_t kPlanAcross = 0x3F0C, kPlanAcrossBytes = 12, kPlanRole = 0x3FB8, kPlanNote = 0x7BE0, kPlanNoteBytes = 8;
constexpr uint64_t kMotionPosition = 0x55C;
// Room in the frames for what PES's functions write, above the slots of their arguments.
constexpr uint64_t kScratchA = 0x40, kScratchB = 0x50, kScratchC = 0x60, kScratchD = 0x70, kScratchE = 0x80;

class PesMatch final : public pes::cross_men::Match {
 public:
  // `given`: the one team a function is handed by its caller, which it reads instead of asking for it.
  PesMatch(PesState& s, uint64_t teams, uint64_t given = 0) : s_(s), teams_(teams), analysis_(At<uint64_t>(teams + kTeamsAnalysis)), given_(given) {}

  const Vec3& Ball() override { return At<Vec3>(analysis_ + kAnalysisBall); }
  float BoxLine() override { return At<float>(Field() + 0x18); }
  float BoxHalfWidth() override { return At<float>(Field() + 0x1C); }
  float GoalAreaHalfWidth() override { return At<float>(Field() + 0x14); }
  uint32_t BallHolder() override { return Ask<uint32_t>(pes_fn_140A627E0, teams_, 0); }
  uint32_t NextOnBall() override { return At<uint32_t>(analysis_ + kAnalysisNextOnBall); }
  uint32_t CrossingMan(int side) override { return Ask<uint32_t>(pes_fn_1405969B0, teams_, side); }
  bool OnPitch(uint32_t man) override { return (uint32_t(man) <= 21 && At<uint8_t>(At<uint64_t>(Main() + pes::carrier::kMainMatch) + kMatchOnPitch + man) != 0); }
  float LineOfSide44(int side) override { return At<float>(analysis_ + kAnalysisLine44 + side * kAnalysisSideBytes); }

  int8_t Forward(int side) override { return At<int8_t>(Team(side) + kTeamForward); }
  float SideHeading(int side) override { return At<float>(Team(side) + kTeamHeading); }
  uint32_t SideMan78(int side) override { return At<uint32_t>(Team(side) + kTeamMan78); }
  bool FourMenForced(int side) override { return At<uint8_t>(Team(side) + kTeamFourMen) != 0; }
  int CrossSetting(int side) override { return At<int32_t>(Team(side) + kTeamCrossSetting); }
  bool TeamOrder(int side, int order, uint32_t man) override { return Ask<bool>(pes_fn_140A63950, teams_, side, order, man); }
  bool ManOrdered(int side, uint32_t man) override { return Ask<bool>(pes_fn_140A42210, Team(side) + kTeamPlan, man); }
  int RoleOf(int side, uint32_t number) override { return At<int32_t>(Team(side) + kTeamRole + number * 4); }
  int RoleOfPlan(int side, uint32_t number) override { return At<int32_t>(Team(side) + kTeamPlan + kPlanRole + number * 4); }
  int PositionOf(int side, uint32_t number) override { return At<int32_t>(Team(side) + kTeamPosition + number * 4); }
  int PlanNote7BE0(int side, uint32_t number) override { return At<int32_t>(Team(side) + kTeamPlan + kPlanNote + number * kPlanNoteBytes); }
  float PlanAcross(int side, uint32_t number) override { return At<float>(Team(side) + kTeamPlan + kPlanAcross + number * kPlanAcrossBytes); }
  int Value8E08(int side, uint32_t number) override { return Ask<int32_t>(pes_fn_1408C51F0, Team(side) + kTeamValues, number, 2, 3); }

  const Vec3& Place(uint32_t man) override { return At<Vec3>(Motion(man) + kMotionPosition); }
  int Value(uint32_t man, int which) override { return Ask<uint8_t>(pes_fn_140A61E00, teams_, man, which); }
  uint64_t SideThing(int side) override { return Ask<uint64_t>(pes_fn_140A489D0, Main(), side); }
  bool HasSkill(uint32_t man, int which, uint64_t thing) override { return Ask<bool>(pes_fn_140A64230, man, which, thing); }
  float AirValue(float height, float ability) override { return Ask<float>(pes_fn_140A6DEF0, height, ability, 2); }
  float HisAirValue(uint32_t man) override { return Ask<float>(pes_fn_140A6DF00, man, teams_, 2); }

  uint8_t MenForTheCross(int side) override { return Ask<uint8_t>(pes_fn_140642D00, teams_, side); }
  bool CrossIsOn(int side, uint32_t holder) override { return Ask<bool>(pes_fn_140643A30, teams_, side, holder); }
  bool MayGoForACross(uint32_t man) override { return Ask<bool>(pes_fn_1405A8290, teams_, man, 0); }
  bool CrosserHasRoom(int side) override { return Ask<bool>(pes_fn_140643F50, teams_, side); }
  bool StaysBack(uint32_t man) override { return Ask<bool>(pes_fn_140645BA0, teams_, man); }
  bool MovedAside(uint32_t man, float margin) override { return Ask<bool>(pes_fn_140A4C9A0, teams_, man, margin); }
  bool InTheWayToGoal(uint32_t man) override { return Ask<bool>(pes_fn_1405A4830, teams_, man, 0, uint8_t(1)); }
  bool Check5A4790(int32_t asked) override { return Ask<bool>(pes_fn_1405A4790, teams_, asked, 0, uint8_t(1), uint8_t(0)); }
  bool Check5AAF00(int side) override { return Ask<bool>(pes_fn_1405AAF00, teams_, side); }
  bool Past(float a, float b, uint8_t forward, float slack) override { return Ask<bool>(pes_fn_140A4C720, a, b, forward, slack); }
  const Ranked* RankedFromGoal(int8_t forward) override {
    return &At<Ranked>(Ask<uint64_t>(pes_fn_140A714A0, analysis_, int32_t(forward)));
  }
  uint8_t PlaceInOtherRanking(int8_t forward, uint32_t man) override {
    const uint64_t list = Ask<uint64_t>(pes_fn_140A714E0, analysis_, uint8_t(forward));
    return man < pes::cross_men::kPlayers ? At<Ranking>(list).place_of[man] : 0;
  }

  int Record14(uint32_t man) override { return At<int32_t>(Record(man) + 0x14); }
  int Record1C(uint32_t man) override { return At<int32_t>(Record(man) + 0x1C); }
  int Record20(uint32_t man) override { return At<int32_t>(Record(man) + 0x20); }
  float Record38(uint32_t man) override { return At<float>(Record(man) + 0x38); }
  uint8_t Record45(uint32_t man) override { return At<uint8_t>(Record(man) + 0x45); }
  int Record48(uint32_t man) override { return At<int32_t>(Record(man) + 0x48); }
  int Record13AC(uint32_t man) override { return At<int32_t>(Record(man) + 0x13AC); }
  int Record13C4(uint32_t man) override { return At<int32_t>(Record(man) + 0x13C4); }
  int Record1490(uint32_t man) override { return At<int32_t>(Record(man) + 0x1490); }
  int Record1494(uint32_t man) override { return At<int32_t>(Record(man) + 0x1494); }
  int8_t Doing(uint32_t man) override { return At<int8_t>(DoingOf(man) + 1); }
  float KickHeading(uint32_t man) override { return At<float>(DoingOf(man) + 0x11C); }
  bool HumanSteers(uint32_t man) override {
    const uint64_t controllers = At<uint64_t>(Main() + kMatchControllers);
    for (uint32_t i = 0; i < 24; ++i)
      if (At<uint32_t>(controllers + i * kControllerBytes + kControllerMan) == man)
        return At<uint8_t>(controllers + i * kControllerBytes + kControllerComputer) == 0;
    return false;
  }
  float DirectionFromTo(uint32_t from, uint32_t to) override { return At<float>(analysis_ + kAnalysisDirections + (from * 22 + to) * 4); }
  float DirectionStick(uint32_t man) override { return At<float>(analysis_ + kAnalysisStick + man * 4); }
  uint8_t Depth247BE(uint32_t man) override { return At<uint8_t>(analysis_ + kAnalysisDepth + man); }
  float RankDistance247(uint32_t index) override { return At<float>(analysis_ + kAnalysisRankDistance + index * 8); }
  float Squared4C8EA0(uint32_t from, uint32_t to) override { return Ask<float>(pes_fn_1404C8EA0, analysis_, from, to); }
  float AngleBetween(float a, float b) override { return Ask<float>(pes_fn_14043A0A0, a, b); }

  float Line599E90(int side, uint32_t man) override { return Ask<float>(pes_fn_140599E90, teams_, side, man, 0); }
  Vec3 PointOf76240(uint32_t man) override { return At<Vec3>(Ask<uint64_t>(pes_fn_140A76240, Motion(man))); }
  int PositionCode(uint32_t man) override { return Ask<int32_t>(pes_fn_140A580A0, Record(man)); }
  Vec3 RunOn(const Vec3& from, float heading, float metres) override {
    At<Vec3>(Scratch(kScratchA)) = from;
    At<float>(Scratch(kScratchB)) = heading;
    Ask<void>(pes_fn_140A8F7C0, Scratch(kScratchA), Scratch(kScratchB), metres);
    return At<Vec3>(Scratch(kScratchA));
  }
  uint8_t PointsAhead(uint32_t man) override { return Ask<uint8_t>(pes_fn_140A6E6B0, Motion(man)); }
  const Vec3& PointAhead(uint32_t man, uint8_t i) override { return At<Vec3>(Ask<uint64_t>(pes_fn_140A76210, Motion(man), i)); }
  bool Crosses(Vec3& at, const Vec3& a, const Vec3& b, const Vec3& left, const Vec3& right) override {
    At<Vec3>(Scratch(kScratchC)) = left;
    At<Vec3>(Scratch(kScratchD)) = right;
    At<Vec3>(Scratch(kScratchE)) = Vec3{};
    const bool found = Ask<bool>(pes_fn_140A90D80, Scratch(kScratchE), touch::AddressOf(a), touch::AddressOf(b), Scratch(kScratchC), Scratch(kScratchD));
    at = At<Vec3>(Scratch(kScratchE));
    return found;
  }

  Vec3 Point4DB20(int8_t forward) override {
    Ask<void>(pes_fn_140A4DB20, Scratch(kScratchA), uint8_t(forward));
    return At<Vec3>(Scratch(kScratchA));
  }
  const Ranking& RankedFromMan(uint32_t man) override { return At<Ranking>(analysis_ + kAnalysisFromMan + man * sizeof(Ranking)); }
  bool CrossReaches(uint32_t man, const Vec3& from, const Vec3& to, float reach_m, float room_m) override {
    At<Vec3>(Scratch(kScratchB)) = to;
    At<float>(Scratch(kScratchC)) = reach_m;
    return Ask<bool>(pes_fn_140A53D30, teams_, man, touch::AddressOf(from), Scratch(kScratchB), Scratch(kScratchC), room_m, 0.0f);
  }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  uint64_t Scratch(uint64_t offset) const { return s_.gpr[RSP] + offset; }
  static uint64_t Field() { return At<uint64_t>(Main() + pes::carrier::kMainField); }
  uint64_t Team(int side) { return given_ ? given_ : Ask<uint64_t>(pes_fn_140A48A30, Main(), side); }
  uint64_t Motion(uint32_t man) { return Ask<uint64_t>(pes_fn_140A48A10, Main(), man); }
  uint64_t Record(uint32_t man) { return Ask<uint64_t>(pes_fn_140A489F0, Main(), man); }
  uint64_t DoingOf(uint32_t man) { return Ask<uint64_t>(pes_fn_140A48910, Main(), man); }

  PesState& s_;
  uint64_t teams_, analysis_, given_;
};

// Runs `rule` in a frame as large as PES's function takes; its answer is al.
template <typename Rule>
void In(PesState& s, uint64_t frame, Rule rule, uint64_t given = 0) {
  const uint64_t teams = s.gpr[RCX];
  s.gpr[RSP] -= frame;
  PesMatch match(s, teams, given);
  const uint8_t answer = rule(match);
  s.gpr[RSP] += frame;
  s.gpr[RAX] = answer;
}

// (teams, man)
void GoodInTheAir(PesState& s) {
  const uint32_t man = uint32_t(s.gpr[RDX]);
  In(s, 0x38, [&](PesMatch& m) { return pes::cross_men::GoodInTheAir(m, kStock, man); });
}
void IsOneGoingIn(PesState& s) {
  const int32_t man = int32_t(s.gpr[RDX]);
  In(s, 0x138, [&](PesMatch& m) { return pes::cross_men::IsOneGoingIn(m, kStock, man); });
}
void NobodyElseToStayOut(PesState& s) {
  const int32_t man = int32_t(s.gpr[RDX]);
  In(s, 0xA8, [&](PesMatch& m) { return pes::cross_men::NobodyElseToStayOut(m, kStock, man); });
}
void CrossIsForHim(PesState& s) {
  const int32_t man = int32_t(s.gpr[RDX]);
  In(s, 0x48, [&](PesMatch& m) { return pes::cross_men::CrossIsForHim(m, kStock, man); });
}
// (teams, man, whether his own move counts)
void CrossMayBeForHim(PesState& s) {
  const int32_t man = int32_t(s.gpr[RDX]);
  const bool by_his_move = uint8_t(s.gpr[R8]) != 0;
  In(s, 0x58, [&](PesMatch& m) { return pes::cross_men::CrossMayBeForHim(m, kStock, man, by_his_move); });
}
// (teams, the team, man)
void NoMateBeforeHim(PesState& s) {
  const int32_t man = int32_t(s.gpr[R8]);
  In(s, 0x68, [&](PesMatch& m) { return pes::cross_men::NoMateBeforeHim(m, kStock, man); }, s.gpr[RDX]);
}
// (out, teams, man) -> out
void CrossTarget(PesState& s) {
  const uint64_t out = s.gpr[RCX], teams = s.gpr[RDX];
  const uint32_t man = uint32_t(s.gpr[R8]);
  s.gpr[RSP] -= 0xF8;
  PesMatch match(s, teams);
  const Vec3 at = pes::cross_men::CrossTarget(match, kStock, man);
  s.gpr[RSP] += 0xF8;
  s.wr(out, std::bit_cast<uint32_t>(at.x), 4);
  s.wr(out + 4, std::bit_cast<uint32_t>(at.y), 4);
  s.wr(out + 8, std::bit_cast<uint32_t>(at.z), 4);
  s.gpr[RAX] = out;
}
// (what the caller keeps: teams at +0, the side's team at +8, the side at +0x18) -> the man, or 255
void FreeManForTheCross(PesState& s) {
  const uint64_t asked = s.gpr[RCX];
  const uint64_t teams = At<uint64_t>(asked);
  const int side = At<int32_t>(asked + 0x18);
  s.gpr[RSP] -= 0xB8;
  PesMatch match(s, teams, At<uint64_t>(asked + 8));
  const uint32_t man = pes::cross_men::FreeManForTheCross(match, kStock, side);
  s.gpr[RSP] += 0xB8;
  s.gpr[RAX] = man;
}

}  // namespace

PES_REPLACE_ANSWERS(140644210, GoodInTheAir, 1)
PES_REPLACE_ANSWERS(140642810, IsOneGoingIn, 1)
PES_REPLACE_ANSWERS(140644320, NobodyElseToStayOut, 1)
PES_REPLACE_ANSWERS(1405A7BE0, CrossIsForHim, 1)
PES_REPLACE_ANSWERS(1405A7FE0, CrossMayBeForHim, 1)
PES_REPLACE_ANSWERS(140596240, NoMateBeforeHim, 1)
PES_REPLACE_ANSWERS(140596C30, CrossTarget, 8, {s.gpr[RCX], 12})
PES_REPLACE_ANSWERS(140617A10, FreeManForTheCross, 4)
