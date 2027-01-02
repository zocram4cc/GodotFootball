// The second-line run (action 0x1D): a midfielder coming from behind the front men. Who may make one (0x14060EBF0), where to (0x14060C390), what it
// is worth (0x14060D210) and when it stops (0x1406118E0). The searches for particular cases that the mask asks are still translated. See README.md.
#include <cmath>
#include <cstdint>
#include <cstring>

#include "../defence_memory.hpp"
#include "../pes_replace.hpp"
#include "../role.hpp"
#include "../runs/memory.hpp"
#include "../runs/runs.hpp"
#include "../team_shape.hpp"

#define PES_FUNCTIONS(X)                                                                                                                             \
  X(140CA1A50) X(141E532D0) X(141E532E0) X(140A74EC0) X(140A48A30) X(140A489D0) X(140A48A10) X(140A489F0) X(140A50250) X(140611CE0) X(14060F9F0)   \
  X(1405938A0) X(140611140) X(14060FE20) X(140610A30) X(1406121E0) X(1405969B0) X(140A4F210) X(140A4C720) X(14043A0A0) X(140A4F1E0) X(14060C720)   \
  X(140611AE0) X(140611A00) X(140A4F230) X(140593430) X(140612660) X(140A40000) X(140A64030) X(140A401C0) X(140A714E0) X(140A4C9A0) X(140A534A0)   \
  X(140439EF0) X(140A4E120) X(140A4C930) X(1405A2F40) X(140A4D2C0) X(140A4EAF0) X(1405A4830) X(1405A8290) X(140A62850) X(1404C8EA0) X(140A92D40)   \
  X(14060CA60) X(140A71500) X(14060CB50) X(1405C0F00) X(14059ED10) X(1405A3080) X(140A8F7C0) X(140A90D80) X(14050F560) X(140A627E0) X(140A51320)   \
  X(140688C00)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::Call;
using pes::Role;
using pes::defence::NumberOf;
using pes::runs::Context;
using pes::runs::kBodyAction;
using pes::runs::kBodyX;
using pes::runs::kHistoryBytes;
using pes::runs::kHistoryNow;
using pes::runs::kHistorySince;
using pes::runs::kPassGet;
using pes::runs::kRecordBytes;
using pes::runs::kRounding;
using pes::runs::kTeamHistory;
using pes::runs::kTeamStates;
using pes::runs::Record;
using enum pes::runs::Run;
using pes::shape::AddressOf;
using pes::shape::kMatchOnPitch;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8, R9 = 9 };

// The run's object: the mask's notes, a byte and one man each, and where a man noted for them goes.
constexpr uint64_t kTargets = 0x60, kLinks = 0xE5, kRecords = 0x120, kSetUp = 0x288 /* a byte: the whole side's run of one kind */, kFirstMan = 0x28C,
                   kSecondMan = 0x290, kThirdMan = 0x294, kFourthMan = 0x298, kFifthMan = 0x29C, kSpot = 0x2A0, kUnknown2A4 = 0x2A4, kNotes = 0x288,
                   kNotesBytes = 0x24;
constexpr uint32_t kNobody = 0xFF;
constexpr uint8_t kFlags[8] = {0, 1, 1, 0, 1, 1, 1, 0};
constexpr int kKindSetUp = 6, kKindFirst = 8, kKindSecond = 9, kKindFifth = 0x17;
// The team.
constexpr uint64_t kTeamHeading = 0x250, kTeamForward = 0x254, kTeamUnknownA508 = 0xA508, kTeamMayRun = 0xB8B8, kTeamRoles = 0x4C00,
                   kTeamStays = 0x87D0, kTeamStayBytes = 8;
constexpr int kPassSupport = 0x22, kCenteringRun = 0x26;
// The match and its analysis.
constexpr uint64_t kMainMatch = 0x270, kMainPitch = 0x2AA8, kMatchBothSince = 0x119C, kAnalysisOfMatchAi = 0x18, kEventsOfMatchAi = 0xE0,
                   kAnalysisOwnLine = 0x38, kAnalysisLineX = 0x3C, kAnalysisDeepLine = 0x40, kAnalysisTheirLine = 0x44, kAnalysisLineBytes = 0x14,
                   kAnalysisBall = 0x2482C, kAnalysisFacingOfMen = 0x247D4, kRanksOfMen = 0xB2;
constexpr uint64_t kBodyFacing = 0x554, kPitchHalfWidth = 0x04, kPitchFar = 0x18;
constexpr int kRunSwitch = 0x1B;          // handed to 0x140CA1A50, which answers yes to anything in the finished game
constexpr int kOrchestrator = 13, kHolePlayer = 9;  // playing styles by their bits
constexpr float kSettled_s = 3.0f;        // the ball won, and the sides as they are, at least so long
constexpr float kBallBack = -5.5f, kBallBackGraded = -15.5f;  // the ball no farther back than this; the second when our man on the ball has a grade above 0 (0x140A50250)
constexpr float kLineSlack = -5.0f, kTurnedAway_deg = 140.0f, kCrowdAtLine_m = 7.0f;
constexpr int kCrowdEnough = 5;
constexpr float kBehindBall = -12.0f;
constexpr uint8_t kNearRank = 4;
constexpr int kLevelThatMayBeNear = 3;
constexpr float kOwnShadow = -13.0f, kBesideBall_squared = 324.0f, kFacingAway_deg = 55.0f;
constexpr float kRunAgain_s = 3.0f, kPastLine_m = -5.0f;
constexpr float kNarrower_m = 10.0f, kWider_m = 20.0f, kMarkedBehind_deg = 110.0f;
constexpr float kShortOfLine_m = -7.0f, kAheadOfBall_m = 10.0f, kBetweenLines_m = 7.0f;
constexpr float kCorridor_m = 30.0f, kMarkedSquared = 36.0f, kTowardGoal_deg = 52.0f;
constexpr float kTurn_rad = 6.2831854820251465f, kDegreesPerRadian = 57.2957763671875f, kTurn_deg = 360.0f;
constexpr float kFifthWide_m = 20.0f, kSetUpBeside_m = 4.0f, kFarAlong_m = 10000.0f, kBonus = 14.0f;
constexpr float kNowhere = -1.0f;

// What 0x140612660 gives out for a man: the numbers of his kind of second-line run.
struct Allowance {
  float ahead_of_ball, across, reach, unknown_0C;
  uint8_t search_kind, search_step, unknown_12[2];  // the two bytes the general search takes
  float lines_slack, corridor;
  uint8_t most_in_corridor, wait_seconds, unknown_1E[2];
};
static_assert(offsetof(Allowance, search_kind) == 0x10 && offsetof(Allowance, lines_slack) == 0x14 && offsetof(Allowance, most_in_corridor) == 0x1C &&
              offsetof(Allowance, wait_seconds) == 0x1D);

class Asked {  // what the mask and the place share
 public:
  Asked(PesState& s, uint64_t run, uint64_t ctx_at, const Context& c) : s_(s), run_(run), ctx_at_(ctx_at), c_(c) {}

 protected:
  uint64_t Analysis() const { return At<uint64_t>(c_.match_ai + kAnalysisOfMatchAi); }
  float Of(uint64_t line, int side) const { return At<float>(Analysis() + line + kAnalysisLineBytes * side); }
  int Other() const { return uint32_t(c_.side) <= 1 ? c_.side == 0 : 0; }
  uint64_t Body(uint32_t player) { return Call<uint64_t>(s_, pes_fn_140A48A10, Main(), player); }
  bool Styled(uint32_t player, int style) {
    const uint64_t object = Call<uint64_t>(s_, pes_fn_140A489D0, Main(), c_.side);
    return Call<bool>(s_, pes_fn_140A64030, player, style, object, c_.team);
  }
  // Of our man on the ball, or the one who goes for it: a grade in his record (+0xE4, OPEN which).
  int CarriersGrade() { return Call<int>(s_, pes_fn_140A50250, c_.match_ai, c_.side, 2); }
  bool Past(float a, float b, uint8_t forward, float slack) { return Call<bool>(s_, pes_fn_140A4C720, a, b, forward, slack); }

  PesState& s_;
  const uint64_t run_, ctx_at_;
  const Context& c_;
};

class Mask : public Asked {
 public:
  Mask(PesState& s, uint64_t run, uint64_t ctx_at, const Context& c, uint64_t team_arg) : Asked(s, run, ctx_at, c), team_arg_(team_arg) {}

  uint32_t Men() {
    for (uint64_t note : {kFirstMan, kFourthMan, kSecondMan, kThirdMan}) At<uint32_t>(run_ + note) = kNobody;
    At<uint64_t>(run_ + kFifthMan) = kNobody;  // the fifth man, and the first half of the spot after it
    At<uint64_t>(run_ + kUnknown2A4) = 0;
    uint32_t mask = 0;
    if (!Call<bool>(s_, pes_fn_140CA1A50, kRunSwitch)) return 0;
    At<uint8_t>(run_ + kSetUp) = 0;
    if (At<int32_t>(c_.team + kTeamUnknownA508) == 0) return 0;
    const uint64_t match = At<uint64_t>(Main() + kMainMatch);
    const int settled = int(int64_t(Call<float>(s_, pes_fn_141E532D0) * kSettled_s + kRounding));
    if (Call<uint32_t>(s_, pes_fn_140A74EC0, At<uint64_t>(c_.match_ai + kEventsOfMatchAi), match) < uint32_t(settled)) return 0;
    const uint32_t both = At<uint32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchBothSince);
    if (both < uint32_t(int64_t(Call<float>(s_, pes_fn_141E532D0) * kSettled_s + kRounding))) return 0;
    match_ = match;
    ball_ = Analysis() + kAnalysisBall;
    forward_ = At<uint8_t>(Call<uint64_t>(s_, pes_fn_140A48A30, Main(), c_.side) + kTeamForward);
    grade_ = CarriersGrade();
    const float back = grade_ > 0 ? kBallBackGraded : kBallBack;
    if (back > Forward() * BallX()) return 0;

    const bool set_up = Call<bool>(s_, pes_fn_140611CE0, ctx_at_);
    At<uint8_t>(run_ + kSetUp) = set_up;
    if (set_up) return Call<uint32_t>(s_, pes_fn_14060F9F0, ctx_at_, team_arg_);
    if (!Call<bool>(s_, pes_fn_1405938A0, c_.match_ai, c_.side, 0x7E)) return 0;
    // Four searches for a particular case; the first that finds one is the whole answer.
    if (Call<bool>(s_, pes_fn_140611140, run_, ctx_at_, team_arg_, AddressOf(mask)) || Call<bool>(s_, pes_fn_14060FE20, run_, ctx_at_, team_arg_, AddressOf(mask)) ||
        Call<bool>(s_, pes_fn_140610A30, run_, ctx_at_, team_arg_, AddressOf(mask)) || Call<bool>(s_, pes_fn_1406121E0, run_, ctx_at_, team_arg_, AddressOf(mask)))
      return mask;
    if (!TheMomentIsRight()) return 0;
    for (int man = 0; man < kTeamSize; ++man)
      if (May(man)) mask |= 1u << man;
    return mask;
  }

 private:
  float Forward() const { return float(int8_t(forward_)); }
  float BallX() const { return At<float>(ball_); }
  bool IsOnThePitch(uint32_t player) const { return (uint32_t(player) <= 21 && At<uint8_t>(match_ + kMatchOnPitch + player) != 0); }

  bool TheMomentIsRight() {
    const uint32_t passer = Call<uint32_t>(s_, pes_fn_1405969B0, c_.match_ai, c_.side);
    float out;
    heading_ = At<float>(Call<uint64_t>(s_, pes_fn_140A4F210, AddressOf(out), forward_));
    facing_ = At<float>(Body(passer) + kBodyFacing);
    own_line_ = Of(kAnalysisOwnLine, c_.side);
    if (!Past(own_line_, BallX(), forward_, kLineSlack) &&
        std::fabs(Call<float>(s_, pes_fn_14043A0A0, heading_, facing_)) > kTurnedAway_deg)
      return false;
    // Nobody of ours on such a run already, and not a crowd of ours at the deeper line.
    const float deep = Of(kAnalysisDeepLine, Other());
    uint8_t crowd = 0;
    for (int man = 0; man < kTeamSize; ++man) {
      const uint32_t player = uint32_t(c_.side * kTeamSize + man);
      const uint64_t body = Body(player);
      if (At<int32_t>(c_.team + kTeamStates + 4 * man) == kSecondLine) return false;
      if (!(std::fabs(At<float>(body + kBodyX) - deep) > kCrowdAtLine_m) && ++crowd >= kCrowdEnough) return false;
    }
    const float line = Of(kAnalysisLineX, c_.side);
    if (Call<int>(s_, pes_fn_140A4F1E0, ball_, forward_) != 0 && !Past(line, BallX(), forward_, kLineSlack)) return false;

    crowded_ = false;
    may_go_ = true;
    if (!Call<bool>(s_, pes_fn_14060C720, ctx_at_)) {
      if (Call<bool>(s_, pes_fn_140611AE0, ctx_at_) || Call<bool>(s_, pes_fn_140611A00, ctx_at_)) crowded_ = true;
      else may_go_ = false;
    }
    uint8_t level = 0;
    uint32_t unused = 0;
    Call(s_, pes_fn_140A4F230, c_.match_ai, AddressOf(level), AddressOf(unused));
    level_ = level;
    their_line_ = Of(kAnalysisTheirLine, Other());
    return true;
  }

  bool May(int man) {
    const uint32_t player = uint32_t(c_.side * kTeamSize + man);
    if (!IsOnThePitch(player)) return false;
    const uint64_t he = Body(player) + kBodyX;
    if (!Call<bool>(s_, pes_fn_140593430, c_.match_ai, c_.team, player, 0x7E)) return false;
    if (Forward() * At<float>(he) > At<float>(At<uint64_t>(Main() + kMainPitch) + kPitchFar)) return false;
    Allowance allow{};
    Call(s_, pes_fn_140612660, AddressOf(allow), ctx_at_, player);
    const int32_t state = At<int32_t>(c_.team + kTeamStates + 4 * man);
    if (!Call<bool>(s_, pes_fn_140A40000, state, int(kSecondLine), player, team_arg_)) return false;
    if (Styled(player, kOrchestrator)) return false;
    const bool hole_player = Styled(player, kHolePlayer);
    const bool free_hole_player = hole_player && grade_ > 0;
    if (!free_hole_player && !(At<int32_t>(c_.team + kTeamMayRun) >> man & 1)) return false;
    if (state == kPassSupport) {
      const uint64_t latest = Call<uint64_t>(s_, pes_fn_140A401C0, c_.team + kTeamHistory + kHistoryBytes * man, 0);
      const uint32_t age = At<uint32_t>(latest + kHistoryNow) - At<uint32_t>(latest + kHistorySince);
      if (age < uint32_t(Call<int>(s_, pes_fn_141E532E0)) * allow.wait_seconds) return false;
    }
    const uint8_t rank = At<uint8_t>(Call<uint64_t>(s_, pes_fn_140A714E0, Analysis(), forward_) + player + kRanksOfMen);
    bool near = false;  // excused from most of what follows
    if (level_ <= kLevelThatMayBeNear && !Past(BallX(), At<float>(he), forward_, kBehindBall) && rank <= kNearRank) near = true;
    else if (hole_player) near = grade_ > 0;

    if (!may_go_) {
      if (!hole_player) return false;
      if (!free_hole_player && !Call<bool>(s_, pes_fn_140A4C9A0, c_.match_ai, player, kOwnShadow)) return false;
    }
    if (!hole_player) {
      if (Call<bool>(s_, pes_fn_140A534A0, c_.match_ai, player)) {
        const float bearing = Call<float>(s_, pes_fn_140439EF0, ball_, he);
        const float x = At<float>(he) - BallX(), z = At<float>(he + 8) - At<float>(ball_ + 8);
        if (!near && kBesideBall_squared > z * z + x * x && kFacingAway_deg > std::fabs(Call<float>(s_, pes_fn_14043A0A0, facing_, bearing))) return false;
      }
      if (At<uint32_t>(c_.run_timers + 4 * man) > 0) return false;  // not so soon after his last
    }
    const uint32_t again = uint32_t(int64_t(Call<float>(s_, pes_fn_141E532D0) * kRunAgain_s + kRounding));
    if (Call<uint32_t>(s_, pes_fn_140A4E120, c_.match_ai, player, int(kSecondLine)) < again && Past(their_line_, At<float>(he), forward_, kPastLine_m))
      return false;
    if (RoleOf(man) < Role::kCentralMidfielder) return false;
    if (RoleOf(man) > Role::kAttackingMidfielder) return false;
    if (!near) {
      if (Call<bool>(s_, pes_fn_140A4C930, c_.match_ai, player, At<float>(he))) return false;
      if (!Past(BallX(), At<float>(he), forward_, -allow.ahead_of_ball)) return false;
    }
    float across = allow.across;
    if (crowded_) across = kNarrower_m < across ? kNarrower_m : across;
    const float z = At<float>(he + 8), ball_z = At<float>(ball_ + 8);
    if (std::fabs(ball_z - z) > across) return false;
    const float dx = At<float>(he) - BallX(), dz = z - ball_z;
    const float reach = allow.reach + (free_hole_player ? kWider_m : 0.0f);
    if (dz * dz + dx * dx > reach * reach) return false;
    const float behind_him = At<float>(Analysis() + kAnalysisFacingOfMen + 4 * uint64_t(player));
    if (std::fabs(Call<float>(s_, pes_fn_14043A0A0, facing_, behind_him)) > kMarkedBehind_deg) return false;
    if (Call<bool>(s_, pes_fn_1405A2F40, c_.match_ai, player)) return false;
    if (!free_hole_player) {
      if (Call<int>(s_, pes_fn_140A4D2C0, c_.match_ai, he, forward_) != 0) return false;
      if (Past(their_line_, At<float>(he), forward_, kShortOfLine_m)) return false;
      if (Past(BallX(), At<float>(he), forward_, kAheadOfBall_m)) return false;
    }
    if (!free_hole_player && kBetweenLines_m > std::fabs(At<float>(he) - own_line_) && kBetweenLines_m > std::fabs(their_line_ - At<float>(he)))
      return false;
    if (!near && !Past(their_line_, At<float>(he), forward_, -allow.lines_slack)) return false;
    if (Call<uint8_t>(s_, pes_fn_140A4EAF0, c_.match_ai, player, heading_, allow.corridor, kCorridor_m, 0, 1) > allow.most_in_corridor) return false;
    if (MatesAhead(he) > 2) return false;
    if (Call<bool>(s_, pes_fn_1405A8290, c_.match_ai, player, 0)) return false;
    if (Smothered(player)) return false;
    if (!Call<bool>(s_, pes_fn_140A4C9A0, c_.match_ai, player, kBehindBall) && TowardTheGoal(he)) return false;
    return Call<bool>(s_, pes_fn_14060CA60, c_.match_ai, player, he);
  }

  Role RoleOf(int man) {
    return At<Role>(Call<uint64_t>(s_, pes_fn_140A48A30, Main(), c_.side) + kTeamRoles + 4 * man);
  }

  uint8_t MatesAhead(uint64_t he) {
    uint8_t n = 0;
    for (int man = 0; man < kTeamSize; ++man) {
      const uint32_t mate = uint32_t(c_.side * kTeamSize + man);
      if (!IsOnThePitch(mate)) continue;
      if (!Call<bool>(s_, pes_fn_1405A4830, c_.match_ai, mate, 0, 1)) continue;
      if (At<int32_t>(c_.team + kTeamStates + 4 * man) == kCenteringRun) continue;
      if (Past(At<float>(he), At<float>(Body(mate) + kBodyX), forward_, 0.0f)) ++n;
    }
    return n;
  }

  // His marker (whom 0x140A62850 names) is close, and is not one who stays where he is.
  bool Smothered(uint32_t player) {
    const uint32_t marker = Call<uint32_t>(s_, pes_fn_140A62850, c_.match_ai, player);
    if (marker >= kPlayers) return false;
    const uint32_t man = marker % kTeamSize;
    if (At<int32_t>(Call<uint64_t>(s_, pes_fn_140A48A30, Main(), Other()) + kTeamStays + kTeamStayBytes * man) != 0) return false;
    return kMarkedSquared > Call<float>(s_, pes_fn_1404C8EA0, Analysis(), marker, player);
  }

  // The way from the ball to the spot on their line at his height across is near the way the team heads.
  bool TowardTheGoal(uint64_t he) {
    const float ball_z = At<float>(ball_ + 8), ball_x = BallX(), z = At<float>(he + 8);
    float way = 0.0f;
    if (!(z == ball_z && their_line_ == ball_x)) {
      way = Call<float>(s_, pes_fn_140A92D40, their_line_ - ball_x, z - ball_z);
      if (0.0f > way) way += kTurn_rad;
      way *= kDegreesPerRadian;
    }
    return kTowardGoal_deg > std::fabs(Call<float>(s_, pes_fn_14043A0A0, heading_, way));
  }

  const uint64_t team_arg_;
  uint64_t match_ = 0, ball_ = 0;
  uint8_t forward_ = 0, level_ = 0;
  int grade_ = 0;
  bool crowded_ = false, may_go_ = true;
  float heading_ = 0, facing_ = 0, own_line_ = 0, their_line_ = 0;
};

class Target : public Asked {
 public:
  Target(PesState& s, uint64_t run, uint64_t ctx_at, const Context& c, uint32_t player) : Asked(s, run, ctx_at, c), player_(player) {}

  Vec3 Find() {
    Allowance allow{};
    Call(s_, pes_fn_140612660, AddressOf(allow), ctx_at_, player_);
    const float line = Of(kAnalysisTheirLine, Other());
    Vec3 aim{line, 0, 0};
    const uint64_t he = Body(player_) + kBodyX;
    Vec3 to{};
    if (Is(kFirstMan)) return AlongHisRun(he, line);
    if (Is(kFourthMan)) return At<Vec3>(run_ + kSpot);
    if (Is(kSecondMan)) return {line, 0.0f, At<float>(run_ + kSpot + 8)};
    if (Is(kFifthMan)) return {line, 0.0f, kFifthWide_m};
    const float z = At<float>(he + 8);
    if (At<uint8_t>(run_ + kSetUp) != 0) {
      const float ball_z = At<float>(Analysis() + kAnalysisBall + 8);
      aim.z = (0.0f > z - ball_z ? -1.0f : 1.0f) * kSetUpBeside_m + ball_z;
      if (Search(aim, to, 0, 2)) return to;
    } else {
      aim.z = z;
    }
    if (!Search(aim, to, allow.search_kind, allow.search_step) || (!FreeHolePlayer() && Call<bool>(s_, pes_fn_1405A3080, c_.match_ai, player_, AddressOf(to), 1, 1)))
      to.y = kNowhere;
    return to;
  }

 private:
  bool FreeHolePlayer() {  // both are asked, whatever the first says
    const bool hole_player = Styled(player_, kHolePlayer);
    const int grade = CarriersGrade();
    return hole_player && grade > 0;
  }
  bool Is(uint64_t which) const { return At<uint32_t>(run_ + which) == player_; }
  bool Search(const Vec3& aim, Vec3& to, uint8_t kind, uint8_t step) {
    return Call<bool>(s_, pes_fn_14059ED10, c_.match_ai, player_, AddressOf(aim), AddressOf(to), 0xFF, kind, step, 1);
  }
  // The first man runs on where he was heading, as far as their line.
  Vec3 AlongHisRun(uint64_t he, float line) {
    const float spot_x = At<float>(run_ + kSpot), spot_z = At<float>(run_ + kSpot + 8);
    float way = 0.0f;
    if (!(spot_z == At<float>(he + 8) && spot_x == At<float>(he))) {
      way = Call<float>(s_, pes_fn_140A92D40, spot_x - At<float>(he), spot_z - At<float>(he + 8));
      if (0.0f > way) way += kTurn_rad;
      way *= kDegreesPerRadian;
    }
    Vec3 far = At<Vec3>(he);
    if (way >= kTurn_deg) way -= kTurn_deg;  // a whisker short of a full turn rounds up to one
    Call(s_, pes_fn_140A8F7C0, AddressOf(far), AddressOf(way), kFarAlong_m);
    const float wide = At<float>(At<uint64_t>(Main() + kMainPitch) + kPitchHalfWidth);
    const Vec3 one{line, 0.0f, wide}, other{line, 0.0f, -wide};
    Vec3 hit{};
    if (Call<bool>(s_, pes_fn_140A90D80, AddressOf(hit), he, AddressOf(far), AddressOf(one), AddressOf(other))) return hit;
    return {line, 0.0f, At<float>(run_ + kSpot + 8)};
  }

  const uint32_t player_;
};

// (the run, what the manager handed out, the team) -> a bit a man
void SecondLineMask(PesState& s) { s.gpr[RAX] = Mask(s, s.gpr[RCX], s.gpr[RDX], At<Context>(s.gpr[RDX]), s.gpr[R8]).Men(); }

// (the run, the place to fill, what the manager handed out, the man) -> the place
void SecondLineTarget(PesState& s) {
  const uint64_t out = s.gpr[RDX];
  const Vec3 to = Target(s, s.gpr[RCX], s.gpr[R8], At<Context>(s.gpr[R8]), uint32_t(s.gpr[R9])).Find();
  At<Vec3>(out) = to;
  s.gpr[RAX] = out;
}

// (the run, what the manager handed out, the man) -> the worth
void SecondLineWorth(PesState& s) {
  const uint64_t run = s.gpr[RCX], ctx_at = s.gpr[RDX];
  const Context& c = At<Context>(ctx_at);
  const uint32_t player = uint32_t(s.gpr[R8]);
  const uint32_t man = NumberOf(player);
  const uint64_t place = run + kTargets + sizeof(Vec3) * man;
  if (0.0f > At<float>(place + 4)) return s.set_x_f32(0, 0.0f);
  const auto record = [&](int kind) {
    Record r{.kind = kind};
    std::memcpy(r.flags, kFlags, sizeof r.flags);
    At<Record>(run + kRecords + kRecordBytes * man) = r;
  };
  if (At<uint32_t>(run + kFifthMan) == player) record(kKindFifth);
  else if (At<uint8_t>(run + kSetUp) != 0) record(kKindSetUp);
  else {
    const uint64_t object = Call<uint64_t>(s, pes_fn_140A489D0, Main(), c.side);
    const bool hole_player = Call<bool>(s, pes_fn_140A64030, player, kHolePlayer, object, c.team);
    const int grade = Call<int>(s, pes_fn_140A50250, c.match_ai, c.side, 2);
    if (!(hole_player && grade > 0) && !Call<bool>(s, pes_fn_14060CB50, run, ctx_at, player, place)) return s.set_x_f32(0, 0.0f);
    if (At<uint32_t>(run + kFirstMan) == player) record(kKindFirst);
    else if (At<uint32_t>(run + kSecondMan) == player) {
      record(kKindSecond);
      At<uint8_t>(run + kLinks + man) = uint8_t(NumberOf(At<uint32_t>(run + kThirdMan)));  // his run is tied to the third man's
    }
  }
  // The analysis' measure of him by his rank; more where a playing style of his runs this run.
  const uint64_t measures = Call<uint64_t>(s, pes_fn_140A71500, At<uint64_t>(c.match_ai + kAnalysisOfMatchAi), At<uint8_t>(c.team + kTeamForward));
  float worth = 0.0f;
  if (player < kPlayers) worth = At<float>(measures + 4 + 8 * (At<uint8_t>(measures + kRanksOfMen + player) + (player >= kTeamSize ? kTeamSize : 0)));
  if (Call<bool>(s, pes_fn_1405C0F00, c.match_ai, player, int(kSecondLine))) worth += kBonus;
  s.set_x_f32(0, worth);
}

// (the run, what the manager handed out, the man) -> true: he stops
bool Stops(PesState& s, const Context& c, uint32_t player) {
  if (Call<bool>(s, pes_fn_14050F560, Call<uint64_t>(s, pes_fn_140A489F0, Main(), player))) return true;  // a hand on the pad
  if (Call<uint32_t>(s, pes_fn_140A627E0, c.match_ai, 0) == player) return true;
  const uint64_t body = Call<uint64_t>(s, pes_fn_140A48A10, Main(), player);
  if (Call<int>(s, pes_fn_140A51320, c.match_ai) > 1 && At<uint32_t>(body + kBodyAction) == kPassGet) return true;
  const uint64_t history = c.team + kTeamHistory + kHistoryBytes * NumberOf(player);
  const uint64_t latest = Call<uint64_t>(s, pes_fn_140A401C0, history, 0);
  const uint32_t age = At<uint32_t>(latest + kHistoryNow) - At<uint32_t>(latest + kHistorySince);
  if (age < Call<uint32_t>(s, pes_fn_141E532E0)) return false;  // it lasts a second at least
  return Call<bool>(s, pes_fn_140688C00, c.match_ai, player, int(kSecondLine), c.registry);
}

void SecondLineStops(PesState& s) {
  const Context& c = At<Context>(s.gpr[RDX]);
  const uint32_t player = uint32_t(s.gpr[R8]);
  s.gpr[RAX] = Stops(s, c, player);
}

}  // namespace

PES_REPLACE_ANSWERS(14060EBF0, SecondLineMask, 4, {s.gpr[RCX] + kNotes, kNotesBytes})
PES_REPLACE_ANSWERS(14060C390, SecondLineTarget, 8, {s.gpr[RDX], sizeof(Vec3)})
PES_REPLACE_ANSWERS_A_FLOAT(14060D210, SecondLineWorth, {s.gpr[RCX] + kRecords, 11 * kRecordBytes}, {s.gpr[RCX] + kLinks, 11})
PES_REPLACE_ANSWERS(1406118E0, SecondLineStops, 1)
