// Between PES's match and searches.hpp. What the rules ask that PES answers with a function of its own is asked of that function; what it writes for
// its caller here goes into this frame of the stack, which PES's function has for the same.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "searches.hpp"

#define PES_FUNCTIONS(X)                                                                                                             \
  X(140A627E0) X(140A48A30) X(140A48A10) X(140A489F0) X(140A48910) X(140A6C6D0) X(140A92D40) X(140A4F210) X(140A63950) X(140A41B30)  \
  X(140A41B80) X(140A4C720) X(140A4E3F0) X(140A4E250) X(140A4E720) X(140A72FB0) X(141E532D0) X(1408C52E0) X(1404C8E60) X(14043A020)  \
  X(14043A0A0) X(14043C430) X(140A6E300) X(1405A4830) X(140644210) X(140644F10) X(140644B80) X(140644650) X(140644930) X(140645920)  \
  X(140643A30) X(140643F50) X(140645BA0) X(140A714A0) X(140A714E0) X(14044E020) X(14061E7C0) X(140439EF0) X(140A3E190) X(140A4F1E0)  \
  X(140A6CBD0) X(1405969B0) X(140A580A0) X(14124DAD0) X(140458740) X(140A4C9A0) X(140A76240) X(1405A5240) X(140599D90) X(140A63020)  \
  X(140596C30) X(140A401C0) X(140655660)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::run_searches::kStock;
using pes::run_searches::kTeam;
using pes::run_searches::Lines;
using pes::run_searches::Ranking;
using pes::run_searches::Vec3;
namespace touch = pes::touch;
using pes::touch::Main;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kTeamsAnalysis = 0x18, kTeamsBallEvents = 0xE0;
constexpr uint64_t kAnalysisBall = 0x2482C, kAnalysisNextOnBall = 0x2483C, kAnalysisDepth = 0x247BE, kAnalysisLine40 = 0x40, kAnalysisLine44 = 0x44;
constexpr uint64_t kAnalysisSideBytes = 20;
constexpr uint64_t kMatchOnPitch = 0x1748;
constexpr uint64_t kTeamMan78 = 0x78, kTeamHeading = 0x250, kTeamForward = 0x254, kTeamFlag29C = 0x29C, kTeamFlagBytes = 64, kTeamPosition = 0x4C00,
                   kTeamFlagsMan = 0x8E08, kTeamRole = 0xA2A0, kTeamRecord = 0xA2CC, kTeamRecordBytes = 52, kTeamValueB748 = 0xB748,
                   kTeamFourMen = 0xB8A2, kTeamCrossSetting = 0xB8A4;
constexpr uint64_t kMotionPosition = 0x55C, kMotionFacing = 0x554;
constexpr uint8_t kAll = 255;
// Room in the frames for what PES's functions write: above the slots of their arguments, below the saved registers.
constexpr uint64_t kScratchVector = 0x40, kScratchFloat = 0x50, kScratchReach = 0x54;

class PesMatch final : public pes::run_searches::Match {
 public:
  PesMatch(PesState& s, uint64_t teams) : s_(s), teams_(teams), analysis_(At<uint64_t>(teams + kTeamsAnalysis)) {}

  uint32_t BallHolder() override { return Ask<uint32_t>(pes_fn_140A627E0, teams_, 0); }
  uint32_t NextOnBall() override { return At<uint32_t>(analysis_ + kAnalysisNextOnBall); }
  const Vec3& Ball() override { return At<Vec3>(analysis_ + kAnalysisBall); }
  float BallHeight() override { return Ball().y; }
  const Lines& Pitch() override { return At<Lines>(At<uint64_t>(Main() + pes::carrier::kMainField)); }
  float LineOfSide40(int side) override { return At<float>(analysis_ + kAnalysisLine40 + side * kAnalysisSideBytes); }
  float LineOfSide44(int side) override { return At<float>(analysis_ + kAnalysisLine44 + side * kAnalysisSideBytes); }

  int8_t Forward(int side) override { return At<int8_t>(Team(side) + kTeamForward); }
  float SideHeading(int side) override { return At<float>(Team(side) + kTeamHeading); }
  float AttackHeading(int8_t forward) override {
    Ask<void>(pes_fn_140A4F210, Scratch(kScratchFloat), uint8_t(forward));
    return At<float>(Scratch(kScratchFloat));
  }
  uint32_t SideMan78(int side) override { return At<uint32_t>(Team(side) + kTeamMan78); }
  bool FourMenForced(int side) override { return At<uint8_t>(Team(side) + kTeamFourMen) != 0; }
  int CrossSetting(int side) override { return At<int32_t>(Team(side) + kTeamCrossSetting); }
  void Asked8E08(int side) override { Ask<void>(pes_fn_1408C52E0, Team(side) + kTeamFlagsMan, 1, 3); }
  bool TeamOrder(int side, int order) override { return Ask<bool>(pes_fn_140A63950, teams_, side, order, kAll); }
  bool KeptByConcept(int side, uint32_t number, uint32_t man) override {
    constexpr int kConcept = 1;
    return Ask<bool>(pes_fn_140A41B30, Team(side), kConcept, number) && !Ask<bool>(pes_fn_140A41B80, Team(side), kConcept, man);
  }
  int RoleOf(int side, uint32_t number) override { return At<int32_t>(Team(side) + kTeamRole + number * 4); }
  int PositionOf(int side, uint32_t number) override { return At<int32_t>(Team(side) + kTeamPosition + number * 4); }
  bool Flag29C(int side, uint32_t number) override { return At<uint8_t>(Team(side) + kTeamFlag29C + number * kTeamFlagBytes) != 0; }
  int ValueB748(int side, uint32_t number) override { return At<int32_t>(Team(side) + kTeamValueB748 + number * 4); }
  bool CrossIsOn(int side, uint32_t holder) override { return Ask<bool>(pes_fn_140643A30, teams_, side, holder); }
  bool SideCrosserHasRoom(int side) override { return Ask<bool>(pes_fn_140643F50, teams_, side); }
  bool ManStaysBack(uint32_t man) override { return Ask<bool>(pes_fn_140645BA0, teams_, man); }
  bool MayComeFromBehind(int side) override { return Ask<bool>(pes_fn_1405A5240, teams_, side); }
  float CrossingLine(int side) override { return Ask<float>(pes_fn_140599D90, teams_, side); }

  const Vec3& Place(uint32_t man) override { return At<Vec3>(Motion(man) + kMotionPosition); }
  float Facing(uint32_t man) override { return At<float>(Motion(man) + kMotionFacing); }
  bool OnPitch(uint32_t man) override { return (uint32_t(man) <= 21 && At<uint8_t>(At<uint64_t>(Main() + pes::carrier::kMainMatch) + kMatchOnPitch + man) != 0); }
  uint8_t Depth247BE(uint32_t man) override { return At<uint8_t>(analysis_ + kAnalysisDepth + man); }
  bool InTheWayToGoal(uint32_t man) override { return Ask<bool>(pes_fn_1405A4830, teams_, man, 0, uint8_t(1)); }
  const Vec3& PointOf76240(uint32_t man) override { return At<Vec3>(Ask<uint64_t>(pes_fn_140A76240, Motion(man))); }
  bool Check644210(uint32_t man) override { return Ask<bool>(pes_fn_140644210, teams_, man); }
  bool Check644F10(uint32_t man) override { return Ask<bool>(pes_fn_140644F10, teams_, man); }
  bool Check644B80(uint32_t man) override { return Ask<bool>(pes_fn_140644B80, teams_, man); }
  bool Check644650(uint32_t man) override { return Ask<bool>(pes_fn_140644650, teams_, man); }
  bool Check644930(uint32_t man) override { return Ask<bool>(pes_fn_140644930, teams_, man); }
  bool Check645920(uint32_t man) override { return Ask<bool>(pes_fn_140645920, teams_, man); }
  bool MovedAside(uint32_t man, float margin) override { return Ask<bool>(pes_fn_140A4C9A0, teams_, man, margin); }
  float SquaredFromHolderOrNext(uint32_t man) override { return Ask<float>(pes_fn_1404C8E60, analysis_, man); }
  int PositionCode(uint32_t man) override { return Ask<uint8_t>(pes_fn_140A580A0, Record(man)); }
  uint8_t Record26(uint32_t man) override { return At<uint8_t>(Ask<uint64_t>(pes_fn_14124DAD0, Record(man)) + 0x26); }
  uint8_t Record34(uint32_t man) override { return At<uint8_t>(Ask<uint64_t>(pes_fn_14124DAD0, Record(man)) + 0x34); }
  Vec3 Velocity(uint32_t man) override {
    constexpr float kSlowest_mPerS = 0.6944444179534912f;  // PES's constant, one bit under 2.5 / 3.6
    const uint64_t motion = Motion(man);
    const float slowest = kSlowest_mPerS / TicksPerSecond();
    return At<Vec3>(Ask<uint64_t>(pes_fn_140A6C6D0, motion, Scratch(kScratchVector), slowest));
  }
  float RunsTo(uint32_t man) override {
    constexpr float kSlowest_mPerS = 0.6944444179534912f;  // PES's constant, one bit under 2.5 / 3.6
    const uint64_t motion = Motion(man);
    const float slowest = kSlowest_mPerS / TicksPerSecond();
    return Ask<float>(pes_fn_140458740, motion, slowest);
  }
  bool OtherAhead(uint32_t man, float heading, float half_deg, float length_m) override {
    At<float>(Scratch(kScratchFloat)) = heading;
    At<float>(Scratch(kScratchReach)) = half_deg;
    return Ask<bool>(pes_fn_140A4E3F0, teams_, man, Scratch(kScratchFloat), Scratch(kScratchReach), length_m, uint8_t(0), uint8_t(1), 0.0f);
  }
  int CrowdAround(uint32_t man, float metres) override { return Ask<uint8_t>(pes_fn_140A4E250, teams_, man, metres, 0); }
  bool Near6E300(uint32_t man) override {
    const uint64_t doing = Ask<uint64_t>(pes_fn_140A48910, Main(), man);
    return Ask<bool>(pes_fn_140A6E300, int32_t(At<int8_t>(doing + 1)));
  }
  bool OtherInCone(uint32_t man, float heading, float half_deg, float length_m, bool sixth, bool seventh) override {
    return Ask<bool>(pes_fn_140A4E720, teams_, man, heading, half_deg, length_m, uint8_t(sixth), uint8_t(seventh), 0.0f);
  }

  const Ranking& RankedFromGoal(int8_t forward) override { return At<Ranking>(Ask<uint64_t>(pes_fn_140A714A0, analysis_, uint8_t(forward))); }
  const Ranking& RankedOfOtherWay(int8_t forward) override { return At<Ranking>(Ask<uint64_t>(pes_fn_140A714E0, analysis_, uint8_t(forward))); }
  float SquaredFromRankPoint(const Ranking& list, uint32_t man) override { return Ask<float>(pes_fn_14044E020, touch::AddressOf(list), man); }
  float SquaredFromGoal(int8_t forward, uint32_t man) override { return Ask<float>(pes_fn_14061E7C0, analysis_, uint8_t(forward), man); }
  bool Past(float a, float b, uint8_t forward, float slack) override { return Ask<bool>(pes_fn_140A4C720, a, b, forward, slack); }
  float AngleBetween(float a, float b) override { return Ask<float>(pes_fn_14043A0A0, a, b); }
  float AngleToHeading(float facing, float heading) override {
    At<float>(Scratch(kScratchFloat)) = heading;
    return Ask<float>(pes_fn_14043A020, facing, Scratch(kScratchFloat));
  }
  float Heading(const Vec3& from, const Vec3& to) override {
    At<Vec3>(Scratch(kScratchVector)) = from;  // `from` may be a copy of the rules'
    return Ask<float>(pes_fn_140439EF0, Scratch(kScratchVector), touch::AddressOf(to));
  }
  float Atan2(float x, float z) override { return Ask<float>(pes_fn_140A92D40, x, z); }
  float LaneWidth(uint8_t kind, float length_m) override {
    const Vec3& ball = Ball();
    return Ask<float>(pes_fn_140A72FB0, At<uint64_t>(Main() + pes::carrier::kMainField), kind, ball.x, ball.z, length_m);
  }
  float KmhToATick(float kmh) override { return Ask<float>(pes_fn_14043C430, kmh); }
  float TicksPerSecond() override { return Ask<float>(pes_fn_141E532D0); }

  uint32_t EventKind() override {
    event_ = Ask<uint64_t>(pes_fn_140A3E190, At<uint64_t>(teams_ + kTeamsBallEvents), 0);
    return At<uint32_t>(event_);
  }
  int AreaOfBall(int8_t forward) override { return Ask<int32_t>(pes_fn_140A4F1E0, touch::AddressOf(Ball()), uint8_t(forward)); }
  Vec3 EventEnd() override {
    Ask<void>(pes_fn_140A6CBD0, event_ + 0x50, Scratch(kScratchVector));
    return At<Vec3>(Scratch(kScratchVector));
  }
  uint32_t CrossingMan(int side) override { return Ask<uint32_t>(pes_fn_1405969B0, teams_, side); }
  uint32_t Excluded63020(int side) override { return Ask<uint32_t>(pes_fn_140A63020, teams_, side); }
  Vec3 TargetOf596C30(uint32_t man) override {
    Ask<void>(pes_fn_140596C30, Scratch(kScratchVector), teams_, man);
    return At<Vec3>(Scratch(kScratchVector));
  }
  void TicksOf401C0(int side, uint32_t number, uint32_t& from, uint32_t& to) override {
    const uint64_t record = Ask<uint64_t>(pes_fn_140A401C0, Team(side) + kTeamRecord + number * kTeamRecordBytes, 0);
    to = At<uint32_t>(record + 8);
    from = At<uint32_t>(record + 4);
  }
  int TicksToReach(uint32_t man, const Vec3& point) override {
    At<Vec3>(Scratch(kScratchVector)) = point;
    return Ask<int32_t>(pes_fn_140655660, teams_, man, Scratch(kScratchVector), 0, uint8_t(0));
  }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  uint64_t Scratch(uint64_t offset) const { return s_.gpr[RSP] + offset; }
  uint64_t Team(int side) { return Ask<uint64_t>(pes_fn_140A48A30, Main(), side); }
  uint64_t Motion(uint32_t man) { return Ask<uint64_t>(pes_fn_140A48A10, Main(), man); }
  uint64_t Record(uint32_t man) { return Ask<uint64_t>(pes_fn_140A489F0, Main(), man); }

  PesState& s_;
  uint64_t teams_, analysis_, event_ = 0;
};

// Runs `rule` in a frame as large as PES's function takes.
template <typename Rule>
void In(PesState& s, uint64_t frame, Rule rule) {
  const uint64_t teams = s.gpr[RCX];
  s.gpr[RSP] -= frame;
  PesMatch match(s, teams);
  const uint8_t answer = rule(match);
  s.gpr[RSP] += frame;
  s.gpr[RAX] = answer;
}

// (teams, side, man on the ball)
void CrossIsOn(PesState& s) {
  const int side = int32_t(s.gpr[RDX]);
  const uint32_t holder = uint32_t(s.gpr[R8]);
  In(s, 0xE8, [&](PesMatch& m) { return pes::run_searches::IsCrossOn(m, kStock, side, holder); });
}
// (teams, side)
void MenForTheCross(PesState& s) {
  const int side = int32_t(s.gpr[RDX]);
  In(s, 0x98, [&](PesMatch& m) { return pes::run_searches::MenForTheCross(m, kStock, side); });
}
// (teams, man, where to put the better placed one, whether those in the way are passed over)
void NoBetterPlacedMan(PesState& s) {
  const int32_t man = int32_t(s.gpr[RDX]);
  const uint64_t out = s.gpr[R8];
  const bool keep_blocking = uint8_t(s.gpr[R9]) != 0;
  In(s, 0x108, [&](PesMatch& m) {
    int32_t found = -1;
    const bool none = pes::run_searches::NoBetterPlacedMan(m, kStock, man, found, keep_blocking);
    if (found >= 0) s.wr(out, uint32_t(found), 4);
    return none;
  });
}
// (teams, man)
void StaysBack(PesState& s) {
  const int32_t man = int32_t(s.gpr[RDX]);
  In(s, 0xE8, [&](PesMatch& m) { return pes::run_searches::StaysBack(m, kStock, man); });
}
// (teams, side)
void CrosserHasRoom(PesState& s) {
  const int side = int32_t(s.gpr[RDX]);
  In(s, 0x78, [&](PesMatch& m) { return pes::run_searches::CrosserHasRoom(m, kStock, side); });
}
// (teams, man, whether only a man wide of the middle may)
void MayGoForACross(PesState& s) {
  const int32_t man = int32_t(s.gpr[RDX]);
  const bool wide_only = uint8_t(s.gpr[R8]) != 0;
  In(s, 0x168, [&](PesMatch& m) { return pes::run_searches::MayGoForACross(m, kStock, man, wide_only); });
}

}  // namespace

PES_REPLACE_ANSWERS(140643A30, CrossIsOn, 1)
PES_REPLACE_ANSWERS(140642D00, MenForTheCross, 1)
PES_REPLACE_ANSWERS(1406431E0, NoBetterPlacedMan, 1, {s.gpr[R8], 4})
PES_REPLACE_ANSWERS(140645BA0, StaysBack, 1)
PES_REPLACE_ANSWERS(140643F50, CrosserHasRoom, 1)
PES_REPLACE_ANSWERS(1405A8290, MayGoForACross, 1)
