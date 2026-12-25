// Where PES asks the computer's coach. Everything here knows PES's calling convention and addresses; nothing else in this directory does. What is
// known of them: docs/re/pes-re-match-management.md.
#include <cstring>

#include "../pes_replace.hpp"
#include "pes_coach.hpp"
#include "style.hpp"

// PES's functions these call.
#define PES_FUNCTIONS(X) \
  X(1408C71B0) X(140A3C050) X(140A7D420) X(140A7D450) X(140A7F0F0) X(140A924E0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::computer_coach;
using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8, R9 = 9 };
constexpr float kMinute_units = 3600;

uint32_t Minute(PesState& s) { return uint32_t(int64_t(Call<float>(s, pes_fn_140A3C050, MatchRecord() + kMatchClock))) / uint32_t(kMinute_units); }

// --- How much he risks

// What the match was set up with: both sides' records, and the first of two matches.
constexpr uint64_t kMainSetup = 0x2AD0, kSetupTeams = 0xC400, kSetupTeamBytes = 0x2804, kTeamStrength = 0x04;
constexpr uint64_t kSetupFlags = 0x6284, kSetupLeg = 0xC319, kSetupMustWin_INF = 0xC31B;
constexpr uint32_t kTwoLegs = 1 << 2, kAwayGoalsCount = 1 << 5, kAwayGoalsCountInExtraTime = 1 << 6;

uint64_t Setup() { return At<uint64_t>(Main() + kMainSetup); }

Occasion OccasionOf(PesState& s, int side) {
  constexpr uint64_t kNature = 0xA298, kTables_INF = 0x2308, kTableBytes = 0x38;
  constexpr int kAttacker = 1, kDefender = 2, kTables = 8;
  const uint64_t setup = Setup();
  switch (At<int32_t>(Team(s, side) + kNature)) {
    case kAttacker: return Occasion::kBornAttacker;
    case kDefender: return Occasion::kBornDefender;
    default: break;
  }
  for (int k = 0; k < kTables; ++k) {
    const uint64_t table = setup + kSetupTeams + uint64_t(side) * kSetupTeamBytes + kTables_INF + k * kTableBytes;
    if (Call<bool>(s, pes_fn_140A7D420, table) || Call<bool>(s, pes_fn_140A7D450, table)) return Occasion::kTable;
  }
  if (At<uint8_t>(setup + kSetupMustWin_INF)) return Occasion::kMustWin;
  if (!(At<uint32_t>(setup + kSetupFlags) & kTwoLegs)) return Occasion::kOrdinary;
  switch (At<uint8_t>(setup + kSetupLeg)) {
    case 0: return Occasion::kFirstLeg;
    case 1: return Occasion::kSecondLeg;
    default: return Occasion::kOrdinary;
  }
}

bool AnotherMatchCounts(const Plan& plan, uint64_t teams) {
  constexpr uint64_t kOtherResults_INF = 0x25FF4;
  constexpr int kNoPlace = 8;
  return plan.place_in_table != kNoPlace && At<int8_t>(At<uint64_t>(teams + kTeamsAnalysis) + kOtherResults_INF + plan.side * 8 + plan.place_in_table) != 0;
}

Situation Look(PesState& s, const Plan& plan, uint64_t teams) {
  const int side = plan.side, other = !side;
  const uint64_t setup = Setup();
  const uint32_t flags = At<uint32_t>(setup + kSetupFlags);
  const Statistics statistics(At<uint64_t>(teams + kTeamsBallEvents));
  const auto strength = [&](int of) { return At<float>(setup + kSetupTeams + uint64_t(of) * kSetupTeamBytes + kTeamStrength); };
  const auto first_leg = [&](int of) { return int(Call<uint8_t>(s, pes_fn_140A7F0F0, setup, of)); };
  return {.period = ClockOf(MatchRecord()).period,
          .minute = Minute(s),
          .periods_begun = Call<int32_t>(s, pes_fn_1408C71B0, statistics.at),
          .now = {.own = Goals(s, statistics, side), .others = Goals(s, statistics, other)},
          .first_leg = {.own = first_leg(side), .others = first_leg(other)},
          .is_second_leg = At<uint8_t>(setup + kSetupLeg) == 1,
          .away_goals_count = (flags & kAwayGoalsCount) != 0,
          .away_goals_count_in_extra_time = (flags & kAwayGoalsCountInExtraTime) != 0,
          .is_at_home = side == 0,
          .advantage = strength(side) - strength(other),
          .another_match_counts = AnotherMatchCounts(plan, teams)};
}

// (his plan, the teams): in every frame; he thinks while play is stopped
void ThinkOfStyle(PesState& s) {
  constexpr uint64_t kDice = 0x20;
  constexpr int kHisDice = 2;
  Plan& plan = At<Plan>(s.gpr[RCX]);
  const uint64_t teams = s.gpr[RDX];
  const Play play = ClockOf(MatchRecord()).play;
  if (play != Play::kRunning && play != Play::kAwaitsKick) return;
  if (!plan.knows_the_occasion) plan.occasion = OccasionOf(s, plan.side), plan.knows_the_occasion = 1;
  if (play == Play::kRunning) return;
  struct Bag {
    PesState& s;
    uint64_t dice;
  } bag = {s, AddressOf(plan) + kDice};
  const auto draw = [](void* state, int n) {
    Bag& from = *static_cast<Bag*>(state);
    return Call<int32_t>(from.s, pes_fn_140A924E0, from.dice, n, kHisDice);
  };
  ChooseStyle(plan, Look(s, plan, teams), {draw, &bag});
}

// --- Whom he changes

// (the side's changes)
void ChangeTheTired(PesState& s) { Coach(s, s.gpr[RCX]).ChangeTheTired(); }
void ChangeForTheScore(PesState& s) { Coach(s, s.gpr[RCX]).ChangeForTheScore(); }
void ChangeTheInjured(PesState& s) { Coach(s, s.gpr[RCX]).ChangeTheInjured(); }
void ChangeWhoHasLeft(PesState& s) { Coach(s, s.gpr[RCX]).ChangeWhoHasLeft(); }
// (the side's changes, what happened)
void Hear(PesState& s) { Coach(s, s.gpr[RCX]).Hear(At<Event>(s.gpr[RDX])); }
// (the side's changes, the place that gets free, why)
void WhoComesOn(PesState& s) { s.gpr[RAX] = uint32_t(Coach(s, s.gpr[RCX]).WhoComesOn(int32_t(s.gpr[RDX]), Change::Kind(int32_t(s.gpr[R8])))); }
// (the side's changes, who comes on, who goes off, why)
void WantChange(PesState& s) {
  const bool is_noted = Coach(s, s.gpr[RCX]).Want(int32_t(s.gpr[RDX]), int32_t(s.gpr[R8]), Change::Kind(int32_t(s.gpr[R9])));
  s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | is_noted;
}

}  // namespace

PES_REPLACE(14051E910, ThinkOfStyle, {s.gpr[RCX], 0x40})
constexpr uint64_t kTeamBytes = 0xC148;
#define THE_BENCH {s.gpr[RCX], sizeof(Bench)}
PES_REPLACE_ORDERS(140521090, Hear, THE_BENCH, {At<Bench>(s.gpr[RCX]).team, kTeamBytes})
PES_REPLACE(140523B60, ChangeTheTired, THE_BENCH)
PES_REPLACE(1405242A0, ChangeForTheScore, THE_BENCH)
PES_REPLACE(140523110, ChangeTheInjured, THE_BENCH)
PES_REPLACE(140523910, ChangeWhoHasLeft, THE_BENCH)
PES_REPLACE_ANSWERS(140521930, WhoComesOn, 4, THE_BENCH)
PES_REPLACE_ANSWERS(14051F5F0, WantChange, 1, THE_BENCH)
