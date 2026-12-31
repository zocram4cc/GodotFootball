// The run manager of a team (0x140525530) and the limits it builds (0x140600E40): every other logic frame for each team, it stops the runs that are
// over and lets each kind of run pick its men, in PES's order. The kinds of run themselves are still translated; they are called as PES calls them,
// through their tables. See README.md.
#include <cstddef>
#include <cstdint>
#include <cstring>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "runs.hpp"

#define PES_FUNCTIONS(X)                                                                                                                             \
  X(140A627E0) X(140A48A30) X(140A489D0) X(140A489F0) X(1405A4830) X(1405969B0) X(14050F560) X(140A40820) X(141E532D0) X(140A64030) X(141E5D4C0)     \
  X(140A63950) X(140A50250) X(140A63680) X(140A40BD0) X(140A604D0) X(140601110) X(140600E40)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using namespace pes::runs;
using pes::shape::AddressOf;
using pes::shape::kMatchOnPitch;
using pes::shape::kPlayers;
using pes::shape::kTeamAttackLevel;
using pes::shape::kTeamSize;
using pes::shape::Main;
using pes::At;
using pes::Call;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

// The manager.
constexpr uint64_t kLimits = 0x8, kSelectors = 0x17AC, kReference = 0x17B0, kRunTimers = 0x17B4, kPullTimers = 0x17E0, kLevelSeen = 0x1810,
                   kPriorities = 0x204, kPriorityRow = 0x2C, kTable = 0x2AA0;
constexpr uint64_t kManagerBytes = kTable + 126 * 16 + 8;
struct Registered {
  int32_t action;
  int32_t unused;
  uint64_t selector;
};
static_assert(sizeof(Registered) == 16);
// Its selectors' table of functions.
constexpr uint64_t kPrepare = 0x08, kSelect = 0x10, kStops = 0x18;
// The limits' own table: a number an action, their count, and a row of priorities a man for every action.
constexpr uint64_t kLimitCount = 0x1F8, kRows = 0x1FC, kLimitsBytes = kRows + kRuns * kPriorityRow;
constexpr uint32_t kLimitCountValue = 10;  // PES writes it; nothing of a run reads it
// The team.
constexpr uint64_t kTeamPlayer = 0x78, kTeamStates = 0xA2A0, kTeamRole = 0xB748, kTeamRoleAction = 0xB774, kTeamFlagB6EA = 0xB6EA;
constexpr uint64_t kTeamBytes = 0xC200;
constexpr uint32_t kNoRole = 0x30, kRoleKeepsHim = 0x22;  // OPEN: the team's two words of a man; he keeps his run with the second unless the first
constexpr uint64_t kAnalysisOfCtx = 0x18, kAnalysisBallMan = 0x2483C;
constexpr uint64_t kMainTeams = 0x270 /* the match */, kRegistryVision = 0xC2;
constexpr uint32_t kAttackingFullBacks = 4, kTikiTaka = 6, kWholeTeam = 0xFF;  // the coach's orders
constexpr uint32_t kPlaymakerStyle = 8;  // a playing style by its bit (Classic No. 10, INF), counted where it is active

// What the manager hands its selectors.
struct Context {
  uint64_t match_ai, team, registry;
  int32_t side;
  uint32_t reference;  // the man on the ball, or whom the team plays around
  uint8_t has_carrier;
  int32_t limit;       // of the run that is picking
  uint8_t unknown_28;
  uint64_t priorities, run_timers, pull_timers;
};
static_assert(offsetof(Context, side) == 0x18 && offsetof(Context, has_carrier) == 0x20 && offsetof(Context, limit) == 0x24 &&
              offsetof(Context, priorities) == 0x30 && offsetof(Context, pull_timers) == 0x40);

class Manager {
 public:
  Manager(PesState& s, uint64_t manager, uint64_t team, int side, uint64_t ctx, uint64_t registry)
      : s_(s), manager_(manager), team_(team), ctx_(ctx), registry_(registry), side_(side) {}

  void Tick() {
    Context c{.match_ai = ctx_, .team = team_, .registry = registry_, .side = side_, .reference = 0xFF};
    const uint32_t carrier = Call<uint32_t>(s_, pes_fn_140A627E0, ctx_, 0);
    const bool has_carrier = carrier < kPlayers;
    const uint32_t reference = has_carrier ? carrier : Around();
    if (At<uint32_t>(manager_ + kReference) != reference || At<int32_t>(TeamOf() + kTeamAttackLevel) != At<int32_t>(manager_ + kLevelSeen)) {
      At<uint32_t>(manager_ + kReference) = reference;
      At<int32_t>(manager_ + kLevelSeen) = At<int32_t>(team_ + kTeamAttackLevel);
      Call(s_, pes_fn_140600E40, manager_ + kLimits, ctx_, registry_, side_, reference);
    }
    c.reference = At<uint32_t>(manager_ + kReference);
    c.has_carrier = has_carrier;
    RunTimers();
    c.run_timers = manager_ + kRunTimers;
    c.pull_timers = manager_ + kPullTimers;
    StopRuns(c);
    PickRuns(c);
  }

 private:
  uint64_t TeamOf() { return Call<uint64_t>(s_, pes_fn_140A48A30, Main(), side_); }
  // With nobody on the ball: the team's man, else the analysis's.
  uint32_t Around() {
    const uint32_t his = At<uint32_t>(TeamOf() + kTeamPlayer);
    return his < kPlayers ? his : At<uint32_t>(At<uint64_t>(ctx_ + kAnalysisOfCtx) + kAnalysisBallMan);
  }
  uint32_t Player(int man) const { return uint32_t(side_ * kTeamSize + man); }

  bool SetsOff(uint32_t player) { return Call<bool>(s_, pes_fn_1405A4830, ctx_, player, 0, 1); }

  void RunTimers() {
    for (int man = 0; man < kTeamSize; ++man) {
      const uint32_t player = Player(man);
      uint32_t& run = At<uint32_t>(manager_ + kRunTimers + 4 * man);
      if (run == 0) {
        if (SetsOff(player)) run = uint32_t(Frames(Call<float>(s_, pes_fn_141E532D0), kNoRunAgain_s));
      } else if (!SetsOff(player)) {
        if (Call<uint32_t>(s_, pes_fn_1405969B0, ctx_, side_) == player) run = 0;  // the ball is coming to him
        else --run;
      }
      const int state = At<int32_t>(TeamOf() + kTeamStates + 4 * man);
      uint32_t& pull = At<uint32_t>(manager_ + kPullTimers + 4 * man);
      if (pull == 0) {
        if (state == kPullAway) pull = uint32_t(Frames(Call<float>(s_, pes_fn_141E532D0), kAfterPullingAway_s));
      } else if (state != kPullAway) {
        --pull;
      }
    }
  }

  int Selectors() const { return At<int32_t>(manager_ + kSelectors); }
  const Registered& Selector(int nth) const { return At<Registered>(manager_ + kTable + sizeof(Registered) * nth); }
  static void (*Method(uint64_t selector, uint64_t which))(PesState&) { return pes_dispatch_lookup(At<uint64_t>(At<uint64_t>(selector) + which)).fn; }

  bool IsOnThePitch(uint32_t player) const {
    return At<uint8_t>(At<uint64_t>(Main() + kMainTeams) + kMatchOnPitch + player) != 0;
  }

  // Every run in turn gives up its men that are to stop.
  void StopRuns(const Context& c) {
    for (int nth = 0; nth < Selectors(); ++nth) {
      const uint64_t selector = Selector(nth).selector;
      if (!selector) continue;
      Call(s_, Method(selector, kPrepare), selector, AddressOf(c));
      for (int man = 0; man < kTeamSize; ++man) {
        const uint32_t player = uint32_t(c.side * kTeamSize + man);
        if (Selector(nth).action != At<int32_t>(team_ + kTeamStates + 4 * man)) continue;
        if (At<uint32_t>(team_ + kTeamRole + 4 * man) != kNoRole && At<uint32_t>(team_ + kTeamRoleAction + 4 * man) == kRoleKeepsHim) continue;
        // Gone from the pitch or steered by hand: stopped without asking.
        if (IsOnThePitch(player) && !Call<bool>(s_, pes_fn_14050F560, Call<uint64_t>(s_, pes_fn_140A489F0, Main(), player)) &&
            !Call<bool>(s_, Method(Selector(nth).selector, kStops), Selector(nth).selector, AddressOf(c), player))
          continue;
        Call(s_, pes_fn_140A40820, team_, man);
      }
    }
  }

  uint32_t LimitOf(int action) const { return uint32_t(action) < uint32_t(kRuns) ? At<uint32_t>(manager_ + kLimits + 4 * action) : 0; }

  // Then every run in turn picks: the first of the table has the first choice of the men.
  void PickRuns(Context& c) {
    for (int nth = 0; nth < Selectors(); ++nth) {
      const int action = Selector(nth).action;
      c.priorities = manager_ + kPriorities + int64_t(action) * int64_t(kPriorityRow);
      c.limit = int32_t(LimitOf(action));
      if (const uint64_t selector = Selector(nth).selector) Call(s_, Method(selector, kSelect), selector, team_, AddressOf(c));
    }
  }

  PesState& s_;
  const uint64_t manager_, team_, ctx_, registry_;
  const int side_;
};

// (the manager, the team, its side, the match's AI, the registry)
void Tick(PesState& s) {
  const uint64_t registry = s.rd(s.gpr[RSP] + 0x28, 8);
  Manager(s, s.gpr[RCX], s.gpr[RDX], int32_t(s.gpr[R8]), s.gpr[R9], registry).Tick();
}

// How many may make this run now. `raised`: the man on the ball asks for one level more.
uint8_t LimitFor(PesState& s, uint64_t ctx, uint64_t vision, int side, int run, bool raised) {
  const uint64_t team = Call<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  uint8_t level = At<uint8_t>(team + kTeamAttackLevel);
  const auto told = [&](uint32_t what) { return Call<bool>(s, pes_fn_140A63950, ctx, side, what, kWholeTeam); };
  if (run == kOverlap) {
    if (level == 0) return 0;
    Overlapping at{.level = level};
    at.attacking_full_backs = told(kAttackingFullBacks);
    if (!at.attacking_full_backs) at.low_grade = Call<int>(s, pes_fn_140A50250, ctx, side, 1) < kOverlapGrade;
    return uint8_t(Overlaps(at));
  }
  if (told(kTikiTaka)) {
    if (run == kSecondLine || run == kPullAway) return 0;
    if (run == kChance) return 1;
  }
  bool chance_raised = false;
  if (run == kChance) {
    uint32_t man = Call<uint32_t>(s, pes_fn_140A627E0, ctx, 0);
    if (man >= kPlayers) man = At<uint32_t>(At<uint64_t>(ctx + kAnalysisOfCtx) + kAnalysisBallMan);
    if (man >= kPlayers) man = At<uint32_t>(Call<uint64_t>(s, pes_fn_140A48A30, Main(), side) + kTeamPlayer);
    chance_raised = Call<bool>(s, pes_fn_140A63680, ctx, man);  // OPEN what it asks of him
  }
  if (level < kHighestLevel && (raised || chance_raised)) ++level;
  const auto of_file = [&](uint64_t list) { return At<uint8_t>(vision + list + level * kVisionLevelBytes); };
  switch (run) {
    case kSecondLine: return of_file(kVisionSecondLine);
    case kChance: return of_file(kVisionChance);
    case kCounter: {
      const uint8_t listed = of_file(kVisionCounter);
      return At<uint8_t>(team + kTeamFlagB6EA) != 0 ? uint8_t(kCounterWithFlag) : listed;
    }
    case kLineBreak: return of_file(kVisionLineBreak);
    case kDiagonal: return of_file(kVisionDiagonal);
    default: return of_file(kVisionPullAway);  // the only other run that is asked for
  }
}

// What the match's difficulty lets the computer's side do: 0x140A604D0 of these.
constexpr int kMayRunBehind = 0x0E, kMayCounter = 0x0F, kMayBreakOut = 0x10, kMayCutAcross = 0x11;

// (the table, the match's AI, the registry, the side, the reference)
void BuildLimits(PesState& s) {
  const uint64_t table = s.gpr[RCX], ctx = s.gpr[RDX], registry = s.gpr[R8];
  const int side = int32_t(s.gpr[R9]);
  const uint32_t reference = uint32_t(s.rd(s.gpr[RSP] + 0x28, 4));
  const uint64_t team = Call<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  const uint64_t side_object = Call<uint64_t>(s, pes_fn_140A489D0, Main(), side);
  At<uint32_t>(table + kLimitCount) = 0;
  for (int action = 0; action < kRuns; ++action) {
    At<uint32_t>(table + 4 * action) = 0;
    for (uint64_t man = 0; man < kTeamSize; ++man) At<float>(table + kRows + action * kPriorityRow + 4 * man) = -1.0f;
  }

  bool raised = false;
  if (reference < kPlayers) raised = Call<bool>(s, pes_fn_140A64030, reference, kPlaymakerStyle, side_object, team);
  const uint64_t vision = Call<uint64_t>(s, pes_fn_141E5D4C0, registry, kRegistryVision);

  uint32_t limit[kRuns] = {};
  for (int run : {int(kOverlap), int(kSecondLine), int(kChance), int(kCounter), int(kLineBreak), int(kDiagonal), int(kPullAway)})
    limit[run] = LimitFor(s, ctx, vision, side, run, raised);
  limit[kPostPlay] = kPostPlayAtOnce;

  int32_t level = 0;  // of the computer's play
  Call(s, pes_fn_140A40BD0, team, AddressOf(level));
  const auto may = [&](int what) { return Call<bool>(s, pes_fn_140A604D0, AddressOf(level), what); };
  if (!may(kMayRunBehind)) limit[kSecondLine] = limit[kChance] = 0;
  if (!may(kMayCounter)) limit[kCounter] = 0;
  if (!may(kMayCutAcross)) limit[kDiagonal] = 0;
  if (!may(kMayBreakOut)) limit[kLineBreak] = limit[kPullAway] = 0;

  At<uint32_t>(table + kLimitCount) = kLimitCountValue;
  std::memcpy(reinterpret_cast<void*>(table), limit, sizeof limit);
  Call(s, pes_fn_140601110, table, ctx, side);  // the priorities of the men, by their skills and styles
}

}  // namespace

PES_REPLACE(140525530, Tick, {s.gpr[RCX], kManagerBytes}, {s.gpr[RDX], kTeamBytes})
PES_REPLACE(140600E40, BuildLimits, {s.gpr[RCX], kLimitsBytes})
