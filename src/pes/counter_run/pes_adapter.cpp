// The counter run (action 0x1F): who may make one (0x14060AB00), what it is worth (0x14060A8D0) and when it is stopped (0x14060B410). The two
// searches that name a man for it (0x14060BDD0, 0x14060B590) are still translated. See README.md.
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
  X(140CA1A50) X(14060BDD0) X(14060B590) X(1405938A0) X(1405969B0) X(1405A4830) X(140A48A30) X(140A48A10) X(140A489F0) X(14124DAD0) X(140A714E0)   \
  X(140A4C6E0) X(141E532D0) X(140593430) X(140593BD0) X(141E5D4C0) X(1405C0F00) X(140A40000) X(140A4C720) X(1405951B0) X(140A4C9A0) X(140A4EAF0)   \
  X(1405A8290) X(140A71500) X(140A62180) X(14050F560) X(140A627E0) X(140A51320) X(140A401C0) X(140688C00)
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
using pes::runs::kKeptAtLeast_s;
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

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8 };

// The run's object.
constexpr uint64_t kWorthOf = 0x28, kRecords = 0x120, kNamed = 0x288, kNamedSecond = 0x28C;  // the two men the searches name
constexpr uint32_t kNobody = 0xFF;
constexpr float kWorthOfTheNamed = 200.0f;
constexpr int kKindNamed = 7, kKindNamedSecond = 0x13;
constexpr uint8_t kFlagsNamed[8] = {1, 1, 0, 0, 1, 0, 1, 0};
// The team.
constexpr uint64_t kTeamHeading = 0x250, kTeamForward = 0x254, kTeamHasTheBall = 0x255, kTeamUnknownA508 = 0xA508, kTeamMayCounter = 0xB6E0,
                   kTeamFlagB6EA = 0xB6EA, kTeamAttackLevel = 0xB8A4, kTeamPositions = 0x4C00;
// The match, its analysis and the pitch (OPEN the meaning of the pitch's lines beyond their use).
constexpr uint64_t kMatchPlay = 0x116C, kMatchSinceBall = 0x11A0 /* INF: frames the side has had the ball */, kMainMatch = 0x270, kMainPitch = 0x2AA8,
                   kAnalysisOfMatchAi = 0x18, kAnalysisLines = 0x44, kAnalysisLineBytes = 0x14, kAnalysisOrderOfMen = 0x2470C, kAnalysisBall = 0x2482C,
                   kRanksOfMen = 0xB2, kPitchWidthLine = 0x14, kPitchFar = 0x18, kPitchWingLine = 0x1C, kPitchRunsStop = 0x20;
constexpr uint64_t kRegistryRuns = 0xC3, kRunsMark = 0x90, kRunsLine = 0xA0, kRunsForTheGood = 4;  // spaceRun.o
constexpr uint64_t kGiftsReaction = 0x14;  // an ability (OPEN which) that says how soon after the ball is won he sets off
constexpr int kRunSwitch = 0x19;  // handed to 0x140CA1A50, which answers yes to anything in the finished game
constexpr int kInPlay = 1, kUnderWayAboveLevel = 2, kHighestLevel = 4;
// How many men deep in the queue may still go: by the attack level, more with the flag.
constexpr uint8_t kRankLow = 4, kRankHigh = 6, kRankFlag = 7;
// The wait after winning the ball: none beyond the first ability, a third of a second at the second.
constexpr float kQuickFrom = 40.0f, kQuickFull = 99.0f, kQuickSpan = -59.0f, kThirds = 3.0f;
// Across from the ball, once it is past the first line: 45 m at 5 m ahead of the middle, 15 m at the pitch's far line.
constexpr float kBallAhead_m = 5.0f, kAcrossGain_m = 30.0f, kAcrossLeast_m = 15.0f;
constexpr float kBehindLine_m = 5.0f, kShadow = -17.0f, kShadowDeep = -3.0f, kDeep_m = 10.0f, kWayLength_m = 60.0f, kWayWidth_m = 12.0f;
// Two runners within so much of each other are one too many; wider near the other side's line.
constexpr float kNearLine_m = -17.0f, kAtLine_m = -8.0f, kRoomAtLine_m = 9.0f, kRoom_m = 3.0f, kRoomGain_m = 6.0f, kRoomNear_m = 8.0f,
                kRoomFar_m = 17.0f, kRoomSpan_m = -9.0f, kRoomAcross_m = 12.0f;
// The worth.
constexpr float kDefensiveManBonus = -8.0f /* subtracted */, kStyleBonus = 1.3f, kWingShare = 50.0f, kPercent = 100.0f, kSideBonus = 1.2f;

class Mask {
 public:
  Mask(PesState& s, uint64_t run, uint64_t ctx_at, uint64_t team) : s_(s), run_(run), ctx_at_(ctx_at), c_(At<Context>(ctx_at)), team_(team) {}

  uint32_t Men() {
    if (!Call<bool>(s_, pes_fn_140CA1A50, kRunSwitch)) return 0;
    const uint64_t match_main = At<uint64_t>(Main() + kMainMatch);
    if (At<int32_t>(match_main + kMatchPlay) != kInPlay) At<uint32_t>(run_ + kNamed) = kNobody;
    if (!At<uint8_t>(c_.team + kTeamHasTheBall)) {
      At<uint32_t>(run_ + kNamed) = kNobody;
      return 0;
    }
    uint32_t mask = 0;  // the two searches add the men they name
    Call(s_, pes_fn_14060BDD0, run_, ctx_at_, team_, AddressOf(mask));
    Call(s_, pes_fn_14060B590, run_, ctx_at_, team_, AddressOf(mask));
    if (At<int32_t>(c_.team + kTeamUnknownA508) == 0) return mask;
    if (!Call<bool>(s_, pes_fn_1405938A0, c_.match_ai, c_.side, int(kCounter))) return mask;
    const uint64_t team = Call<uint64_t>(s_, pes_fn_140A48A30, Main(), c_.side);
    if (!At<uint8_t>(team + kTeamMayCounter)) return mask;
    match_ = At<uint64_t>(Main() + kMainMatch);
    since_ball_ = At<uint32_t>(match_ + kMatchSinceBall);
    analysis_ = At<uint64_t>(c_.match_ai + kAnalysisOfMatchAi);
    forward_ = At<uint8_t>(c_.team + kTeamForward);
    Call(s_, pes_fn_1405969B0, c_.match_ai, c_.side);
    const uint8_t level = At<uint8_t>(c_.team + kTeamAttackLevel);
    if (EnoughSetOff(level <= kHighestLevel ? uint8_t(level + kUnderWayAboveLevel) : uint8_t(0))) return mask;
    return Pick(mask, team, level);
  }

 private:
  // The level says how many may be setting off at once, of whatever run.
  bool EnoughSetOff(uint8_t most) {
    uint8_t n = 0;
    for (int man = 0; man < kTeamSize; ++man) {
      if (Call<bool>(s_, pes_fn_1405A4830, c_.match_ai, uint32_t(c_.side * kTeamSize + man), 0, 0)) ++n;
      if (n >= most) return true;
    }
    return false;
  }

  bool IsOnThePitch(uint32_t player) const { return (uint32_t(player) <= 21 && At<uint8_t>(match_ + kMatchOnPitch + player) != 0); }
  float Forward() const { return float(int8_t(forward_)); }
  float BallX() const { return At<float>(analysis_ + kAnalysisBall); }
  float BallZ() const { return At<float>(analysis_ + kAnalysisBall + 8); }
  float OfPitch(uint64_t line) const { return At<float>(At<uint64_t>(Main() + kMainPitch) + line); }
  float Worth(uint32_t player) {
    const auto reckon = pes_dispatch_lookup(At<uint64_t>(At<uint64_t>(run_) + kWorthOf)).fn;
    return Call<float>(s_, reckon, run_, ctx_at_, player, team_);
  }

  uint32_t Pick(uint32_t mask, uint64_t team, uint8_t level) {
    uint32_t under_way = 0;
    for (int man = 0; man < kTeamSize; ++man) {
      const uint32_t player = uint32_t(c_.side * kTeamSize + man);
      if (IsOnThePitch(player) && At<int32_t>(team + kTeamStates + 4 * man) == kCounter) under_way |= 1u << man;
    }
    const int other = uint32_t(c_.side) <= 1 ? c_.side == 0 : 0;
    their_line_ = At<float>(analysis_ + kAnalysisLines + kAnalysisLineBytes * other);
    flag_ = At<uint8_t>(team + kTeamFlagB6EA) != 0;
    const float ahead = Forward() * BallX(), far = OfPitch(kPitchFar);
    const float near_the_middle = ahead <= kBallAhead_m ? 1.0f : ahead >= far ? 0.0f : (ahead - far) / (kBallAhead_m - far);
    const float across_most = near_the_middle * kAcrossGain_m + kAcrossLeast_m;

    for (uint8_t nth = 0; nth < kTeamSize; ++nth) {
      const uint32_t player = At<uint32_t>(analysis_ + kAnalysisOrderOfMen + 8 * (c_.side * kTeamSize + nth));  // the men in the analysis' order
      if (player >= kPlayers || !IsOnThePitch(player) || player == At<uint32_t>(run_ + kNamed)) continue;
      const uint32_t man = player % kTeamSize;
      if (At<Role>(team + kTeamPositions + 4 * man) <= Role::kFullBack) continue;
      const uint64_t he = Call<uint64_t>(s_, pes_fn_140A48A10, Main(), player) + kBodyX;
      if (Open(player, man, he, team, level) && Alone(mask, under_way, player, man, he, across_most)) mask |= 1u << man;
    }
    return mask;
  }

  // The tests on the man himself.
  bool Open(uint32_t player, uint32_t man, uint64_t he, uint64_t team, uint8_t level) {
    const uint8_t rank = At<uint8_t>(Call<uint64_t>(s_, pes_fn_140A714E0, analysis_, forward_) + player + kRanksOfMen);
    const uint8_t deepest = flag_ ? kRankFlag : level <= 1 ? kRankLow : kRankHigh;
    if (rank >= deepest && !Call<bool>(s_, pes_fn_140A4C6E0, analysis_ + kAnalysisBall, he, forward_, kBehindLine_m)) return false;

    const float ability = At<uint8_t>(Call<uint64_t>(s_, pes_fn_14124DAD0, Call<uint64_t>(s_, pes_fn_140A489F0, Main(), player)) + kGiftsReaction);
    const float slowness = ability <= kQuickFrom ? 1.0f : ability >= kQuickFull ? 0.0f : (ability - kQuickFull) / kQuickSpan;
    if (uint32_t(int64_t(Call<float>(s_, pes_fn_141E532D0) / kThirds * slowness)) > since_ball_) return false;

    if (!Call<bool>(s_, pes_fn_140593430, c_.match_ai, c_.team, player, int(kCounter))) return false;
    if (Forward() * At<float>(he) > OfPitch(kPitchFar)) return false;
    if (!Call<bool>(s_, pes_fn_140593BD0, c_.match_ai, player)) return false;
    const uint64_t runs = Call<uint64_t>(s_, pes_fn_141E5D4C0, c_.registry, kRegistryRuns);
    const bool good = At<int32_t>(c_.team + kTeamUnknownA508) == 2 || Call<bool>(s_, pes_fn_1405C0F00, c_.match_ai, player, int(kCounter));
    const uint64_t better = good ? kRunsForTheGood : 0;
    const float mark = At<float>(runs + kRunsMark + better), line = At<float>(runs + kRunsLine + better);
    const uint32_t state = At<uint32_t>(c_.team + kTeamStates + 4 * man);
    if (!Call<bool>(s_, pes_fn_140A40000, state, int(kCounter), player, team_)) return false;
    if (Call<bool>(s_, pes_fn_140A4C720, BallX(), At<float>(he), forward_, line)) return false;
    if (Call<bool>(s_, pes_fn_1405951B0, c_.match_ai, player, -mark)) return false;
    if (Call<bool>(s_, pes_fn_140A4C9A0, c_.match_ai, player, kShadow) &&
        Call<bool>(s_, pes_fn_140A4EAF0, c_.match_ai, player, At<float>(team + kTeamHeading), kWayLength_m, kWayWidth_m, 0, 1))
      return false;
    if (Forward() * At<float>(he) > OfPitch(kPitchFar) - kDeep_m && Call<bool>(s_, pes_fn_140A4C9A0, c_.match_ai, player, kShadowDeep)) return false;
    return !Call<bool>(s_, pes_fn_1405A8290, c_.match_ai, player, 0);
  }

  // Nobody better runs beside him: the worse of two close runners is struck out. Then, with the ball past the first line, not out wide and far from
  // the ball.
  bool Alone(uint32_t& mask, uint32_t under_way, uint32_t player, uint32_t man, uint64_t he, float across_most) {
    const float worth = Worth(player);
    float room = kRoom_m;
    const float x = At<float>(he);
    if (Call<bool>(s_, pes_fn_140A4C720, their_line_, x, forward_, kNearLine_m)) {
      if (Call<bool>(s_, pes_fn_140A4C720, their_line_, At<float>(he), forward_, kAtLine_m)) room = kRoomAtLine_m;
      else {
        const float from_line = std::fabs(At<float>(he) - their_line_);
        const float share = from_line <= kRoomNear_m ? 1.0f : from_line >= kRoomFar_m ? 0.0f : (from_line - kRoomFar_m) / kRoomSpan_m;
        room = share * kRoomGain_m + kRoom_m;
      }
    }
    for (uint32_t other = 0; other < kTeamSize; ++other) {
      if (other == man || (!(under_way >> other & 1) && !(mask >> other & 1))) continue;
      const uint32_t mate = uint32_t(c_.side * kTeamSize) + other;
      const uint64_t body = Call<uint64_t>(s_, pes_fn_140A48A10, Main(), mate);
      if (std::fabs(At<float>(he) - At<float>(body + kBodyX)) > room) continue;
      if (std::fabs(At<float>(he + 8) - At<float>(body + kBodyX + 8)) > kRoomAcross_m) continue;
      if (Worth(mate) > worth) return false;
      mask &= ~(1u << other);
    }
    if (!(Forward() * BallX() > kBallAhead_m)) return true;
    const float z = At<float>(he + 8);
    return !(std::fabs(z) > OfPitch(kPitchWidthLine)) || !(std::fabs(z - BallZ()) > across_most);
  }

  PesState& s_;
  const uint64_t run_, ctx_at_;
  const Context& c_;
  const uint64_t team_;
  uint64_t match_ = 0, analysis_ = 0;
  uint32_t since_ball_ = 0;
  uint8_t forward_ = 0;
  bool flag_ = false;
  float their_line_ = 0;
};

// (the run, what the manager handed out, the team) -> a bit a man
void CounterMask(PesState& s) { s.gpr[RAX] = Mask(s, s.gpr[RCX], s.gpr[RDX], s.gpr[R8]).Men(); }

// (the run, what the manager handed out, the man) -> the worth
void CounterWorth(PesState& s) {
  const uint64_t run = s.gpr[RCX];
  const Context& c = At<Context>(s.gpr[RDX]);
  const uint32_t player = uint32_t(s.gpr[R8]);
  const uint32_t man = player < kPlayers ? player % kTeamSize : 0;
  const bool first = At<uint32_t>(run + kNamed) == player;
  if (first || At<uint32_t>(run + kNamedSecond) == player) {
    Record record{.kind = first ? kKindNamed : kKindNamedSecond, .unknown_0C = 1};
    std::memcpy(record.flags, kFlagsNamed, sizeof record.flags);
    At<Record>(run + kRecords + kRecordBytes * man) = record;
    return s.set_x_f32(0, kWorthOfTheNamed);
  }
  // The nearer to the line of the other side by the analysis' measure the better; more up to the central midfielders, for a playing style that runs
  // this run, and for being on the side of the pitch the team attacks down.
  const uint64_t measures = Call<uint64_t>(s, pes_fn_140A71500, At<uint64_t>(c.match_ai + kAnalysisOfMatchAi), At<uint8_t>(c.team + kTeamForward));
  float worth = 0.0f;
  if (player < kPlayers) worth = At<float>(measures + 4 + 8 * (At<uint8_t>(measures + kRanksOfMen + player) + (player >= kTeamSize ? kTeamSize : 0)));
  if (At<Role>(c.team + kTeamPositions + 4 * man) <= Role::kCentralMidfielder) worth -= kDefensiveManBonus;
  if (Call<bool>(s, pes_fn_1405C0F00, c.match_ai, player, int(kCounter))) worth *= kStyleBonus;
  const uint64_t body = Call<uint64_t>(s, pes_fn_140A48A10, Main(), player);
  const uint64_t pitch = At<uint64_t>(Main() + kMainPitch);
  const float wing = At<float>(pitch + kPitchWingLine), edge = (At<float>(pitch + kPitchWidthLine) - wing) * kWingShare / kPercent + wing;
  const int area = Call<int>(s, pes_fn_140A62180, c.match_ai, c.side, 2);  // the team's Attacking Area: 0 wide, 1 centre (INF)
  const auto across = [&] { return std::fabs(At<float>(body + kBodyX + 8)); };
  if ((area == 0 && across() > edge) || (area == 1 && edge > across())) worth *= kSideBonus;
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
  if (age < uint32_t(int64_t(Call<float>(s, pes_fn_141E532D0) * kKeptAtLeast_s + kRounding))) return false;
  if (Call<bool>(s, pes_fn_140688C00, c.match_ai, player, int(kCounter), c.registry)) return true;
  // Too near the goal line.
  const uint64_t he = Call<uint64_t>(s, pes_fn_140A48A10, Main(), player);
  const float stop = At<float>(At<uint64_t>(Main() + kMainPitch) + kPitchRunsStop);
  const uint64_t team = Call<uint64_t>(s, pes_fn_140A48A30, Main(), c.side);
  return float(At<int8_t>(team + kTeamForward)) * At<float>(he + kBodyX) > stop;
}

void CounterStops(PesState& s) {
  const Context& c = At<Context>(s.gpr[RDX]);
  const uint32_t player = uint32_t(s.gpr[R8]);
  s.gpr[RAX] = Stops(s, c, player);
}

}  // namespace

PES_REPLACE_ANSWERS(14060AB00, CounterMask, 4, {s.gpr[RCX] + kNamed, 8}, {s.gpr[RCX] + kRecords, 11 * kRecordBytes})
PES_REPLACE_ANSWERS_A_FLOAT(14060A8D0, CounterWorth, {s.gpr[RCX] + kRecords, 11 * kRecordBytes})
PES_REPLACE_ANSWERS(14060B410, CounterStops, 1)
