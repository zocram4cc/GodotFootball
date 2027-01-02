// A side's changes in PES's memory, and its coach who makes them: what this directory's adapter reads and calls.
#pragma once
#include <algorithm>
#include <initializer_list>

#include "../match_controller.hpp"
#include "../match_periods/clock.hpp"
#include "substitutions.hpp"

// PES's functions these call.
#define COACH_FUNCTIONS(X)                                                                                                          \
  X(140520350) X(1405208E0) X(140523390) X(140523A10) X(1406006D0) X(1408C51B0) X(1408C8F50) X(1408C9DF0) X(1408CA920) X(140A3AC20) \
  X(140A3B000) X(140A3B320) X(140A3B520) X(140A3C050) X(140A3E940) X(140A3EFA0) X(140A3EFE0) X(140A3F050) X(140A3F130) X(140A3F360) \
  X(140A3F390) X(140A3F570) X(140A489F0) X(140A48A30) X(140A55CF0) X(140A58550) X(140A61E70) X(140A621F0) X(141E53540)
#define DECLARE(va) void pes_fn_##va(PesState& s);
COACH_FUNCTIONS(DECLARE)
#undef DECLARE

namespace pes::computer_coach {

using namespace pes::controller;

template <typename T>
uint64_t AddressOf(const T& it) { return reinterpret_cast<uint64_t>(&it); }
inline uint64_t Team(PesState& s, int side) { return Call<uint64_t>(s, pes_fn_140A48A30, Main(), side); }
inline constexpr uint64_t kTeamsAnalysis = 0x18, kTeamsBallEvents = 0xE0;

// The match's numbers so far.
struct Statistics {
  uint64_t at;
  explicit Statistics(uint64_t ball_events) : at(ball_events + 0x750D0) {}
  uint64_t Of(int side) const { return at + uint64_t(side) * 0x59650; }
};
inline int Goals(PesState& s, const Statistics& statistics, int side) {
  constexpr int kInAll = 5;
  return Call<uint8_t>(s, pes_fn_1408C9DF0, statistics.Of(side), kInAll);
}

struct Change {
  enum Kind : int32_t { kNone = 0, kByThePerson = 1, kHurt = 2, kTired = 3, kForTheScore = 4, kForAGoalkeeper = 5, kForTheOwnMan = 6 } kind;
  int32_t goes_off, comes_on;  // numbers in the squad
};
struct Changes {
  static constexpr uint32_t kMost = 6;
  uint32_t count;
  Change change[kMost];
  uint8_t unknown_4C[4];
};
static_assert(sizeof(Changes) == 0x50);

// PES's object of a side's changes.
struct Bench {
  uint64_t table;
  int32_t side;
  uint32_t made_for_tired, made_for_score;
  uint8_t best_form, unknown_15[3];
  float average_form;
  uint32_t most_goals;  // of one man
  Changes wanted;
  float thought_of_plan_at;  // the clock
  uint8_t has_thought_of_plan, unknown_75[0x2F3];
  uint64_t teams, team;
};
static_assert(offsetof(Bench, wanted) == 0x20 && offsetof(Bench, thought_of_plan_at) == 0x70 && offsetof(Bench, teams) == 0x368 && sizeof(Bench) == 0x378);

// What the match tells the coach.
struct Event {
  enum Kind : int32_t { kFrame = 0, kPeriodBegins = 1, kPeriodEnds = 2, kChangesMade = 4, kMinute = 6, kMenChanged = 0x15, kGoal = 0x1F, kUnknown_27 = 0x27 } kind;
  uint8_t unknown_04[0x0C];
  Period period;    // kPeriodBegins, kMinute
  union {
    int32_t minute;          // kMinute
    Change made[2][6];       // kChangesMade, for each side
  };
  uint8_t unknown_A4[0xA8];
  int32_t scorers_side, scorers_number;  // kGoal
  uint8_t unknown_154[0x14];
  int32_t side_that_scored;
};
static_assert(offsetof(Event, made) == 0x14 && offsetof(Event, scorers_side) == 0x14C && offsetof(Event, side_that_scored) == 0x168);

inline constexpr uint64_t kMainPads = 0x180, kPadsOwnMan = 0x10DC;
inline constexpr uint64_t kTeamChangesLeft = 0x8D, kTeamChanges = 0x90, kTeamRoles = 0x4BD4, kTeamRolesNow = 0x4C00, kTeamSheet = 0x8E08;
inline constexpr uint64_t kSheetCaptain = 0x1438, kSheetTakers = 0x143C, kSheetHelp = 0x1460, kTeamAutomaticChanges = 0xA268, kTeamReadiness = 0xA290;
inline constexpr uint32_t kSuperSub = 1u << 26;

inline uint64_t Pads() { return At<uint64_t>(Main() + kMainPads); }
inline bool IsPlayedByAPerson(PesState& s, int side) { return Call<bool>(s, pes_fn_140A55CF0, Pads(), side); }

// The squads' numbers of the two men are the same; a number of zero is nobody's.
inline bool IsSameMan(uint64_t a, uint64_t b) {
  const uint32_t of_a = uint32_t(a >> 32), of_b = uint32_t(b >> 32);
  return of_a == 0 ? of_b == 0 : of_a == of_b && uint16_t(a) == uint16_t(b);
}

class Coach {
 public:
  Coach(PesState& s, uint64_t bench) : s_(s), bench_(At<Bench>(bench)), squad_(SquadOf(s, bench_.side)), team_(Team(s, bench_.side)) {}

  // Everything the match tells him of comes here.
  void Hear(const Event& event) {
    switch (event.kind) {
      case Event::kFrame: return LookAtTheStoppage();
      case Event::kPeriodBegins:
        if (event.period == Period::kBeforeTheMatch) SeeWhoIsInForm();
        else if (event.period == Period::kOver) ForgetAll();
        return;
      case Event::kPeriodEnds:
        ChangeTheInjured();
        if ((ThePeriod() == Period::kHalfTime || ThePeriod() == Period::kBreakBeforeExtraTime) && !PersonChanges())
          FirstThatWants({&Coach::BringOnTheOwnMan, &Coach::ChangeForTheScore, &Coach::ChangeTheTired});
        return;
      case Event::kChangesMade: return CountThem(event.made[bench_.side]);
      case Event::kMinute: {
        // The two coaches take turns, minute by minute; in the last minute nobody thinks of it.
        const bool is_his_turn = (event.minute & 1) == bench_.side && event.minute != MinutesOf(event.period);
        if (ClockOf(MatchRecord()).play == Play::kRunning && is_his_turn && !PersonChanges())
          FirstThatWants({&Coach::BringOnTheOwnMan, &Coach::ChangeTheTired, &Coach::ChangeForTheScore});
        return;
      }
      case Event::kMenChanged:
        if (!IsWithTheTeam(CaptainsNumber())) ChooseCaptain();
        return ReplaceMissingTakers();
      case Event::kGoal: return ThinkAgainAfterGoal(event);
      case Event::kUnknown_27:
        Call(s_, pes_fn_140A3F130, AddressOf(bench_.wanted), int32_t(Change::kTired));
        Call(s_, pes_fn_140A3F130, AddressOf(Waiting()), int32_t(Change::kTired));
        return;
      default: return;
    }
  }

  // Whether he may change anybody now: a side a person plays only if the person lets him.
  bool MayChange() {
    if (IsPlayedByAPerson(s_, bench_.side) && !HelpsThePerson()) return false;
    return bench_.wanted.count < ChangesLeft() && bench_.wanted.count < Changes::kMost;
  }

  void ChangeTheTired() {
    const Readiness readiness = MayChange() ? HisReadiness() : Readiness::kNever;
    if (readiness == Readiness::kNever || StoppageOf(MatchRecord()).restart == pes::restart::Restart::kPeriodEnd) return;
    constexpr uint64_t kChangesOfTheMatch = 0x18;
    const uint32_t allowed = ChangesAllowedForTheTired(readiness, ThePeriod(), LastMinute(), At<uint8_t>(Rules() + kChangesOfTheMatch));
    if (bench_.made_for_tired >= allowed) return;
    TiredMan tired[kTeamSize];
    const uint32_t count = FindTheTired(tired);
    for (uint32_t k = 0; k < count && k < allowed - bench_.made_for_tired; ++k) {
      const int comes_on = WhoComesOn(tired[k].place, Change::kTired);
      if (comes_on != kNobody && !Want(comes_on, tired[k].place, Change::kTired)) return;
    }
  }

  // The first man for whom it is true goes off at once.
  template <typename Question>
  void ChangeTheHurt(Question has_to_come_off) {
    if (!MayChange()) return;
    for (int place = 0; place < kTeamSize; ++place) {
      const Man& man = squad_.At(place);
      if (!IsThere(man) || !IsOnThePitch(place) || !has_to_come_off(man)) continue;
      if (const int comes_on = WhoComesOn(place, Change::kHurt); comes_on != kNobody) Want(comes_on, place, Change::kHurt);
      return;
    }
  }

  void ChangeTheInjured() {
    ChangeTheHurt([](const Man& man) { return man.injury > 1; });
  }
  void ChangeWhoHasLeft() {
    ChangeTheHurt([](const Man& man) { return man.has_left != 0; });
  }

  void ChangeForTheScore() {
    if (!MayChange() || ThePeriod() == Period::kFirstHalf) return;
    constexpr int kUnknown_6 = 6;
    const Statistics statistics = HisStatistics();
    const int other = !bench_.side;
    if (!WantsAnotherMan({.period = ThePeriod(), .minute = LastMinute(), .own_goals = Goals(s_, statistics, bench_.side), .other_goals = Goals(s_, statistics, other),
                          .own_unknown_6 = CountOfSide(bench_.side, kUnknown_6), .other_unknown_6 = CountOfSide(other, kUnknown_6),
                          .changes_for_the_score = bench_.made_for_score}))
      return;
    if (IsPlayedByAPerson(s_, bench_.side) && HisReadiness() != Readiness::kEarly) return;
    Swap best;
    for (int place = kTeamSize; place < squad_.places; ++place)
      if (const Swap swap = BestSwapFor(place); swap.place != Swap::kNobody && IsBetterSwap(swap, best)) best = swap;
    if (best.bench_place != Swap::kNobody) Want(best.bench_place, best.place, Change::kForTheScore);
  }

  int WhoComesOn(int goes_off, Change::Kind why) {
    // As PES: signed below eleven, then the man's number within the match's (a place below nought can pass for the second side).
    if (goes_off >= kTeamSize || uint32_t(bench_.side) * kTeamSize + uint32_t(goes_off) > 21) return kNobody;
    const Position needed = why == Change::kForAGoalkeeper ? Position::kGoalkeeper : PositionOf(goes_off, 0);
    Rated best{};
    best.place = kNobody;
    for (int place = kTeamSize; place < squad_.places; ++place) {
      const int number = squad_.NumberAt(place);
      const Man& man = squad_.At(place);
      if (number == kNobody || !IsThere(man) || !Call<bool>(s_, pes_fn_140A3AC20, AddressOf(squad_), place, number, Pads()) || IsWanted(number)) continue;
      if (IsOwnMan(man) && man.can_play[int(needed)]) return place;
      const Rated he = Rate({.place = place, .position = Position(man.position), .can_play = man.can_play, .has_super_sub = (man.skills & kSuperSub) != 0,
                             .rating = man.rating[int(needed)]},
                            needed, ThePeriod());
      if (!WillDo(he, why)) continue;
      if (best.place == kNobody || IsBetter(he, best)) best = he;
    }
    return best.place;
  }

  // Puts the change on his list; the next stoppage carries it out.
  bool Want(int comes_on, int goes_off, Change::Kind why) {
    if (!MayChange()) return false;
    const int on = squad_.NumberAt(comes_on), off = squad_.NumberAt(goes_off);
    if (IsWanted(on) || IsWanted(off)) return false;
    Call(s_, pes_fn_140A3EFA0, AddressOf(bench_.wanted), int32_t(why), on, off);
    return true;
  }

 private:
  // --- What he hears

  Changes& Waiting() const { return At<Changes>(bench_.team + kTeamChanges); }  // decided, for the next stoppage
  bool PersonChanges() { return Call<bool>(s_, pes_fn_140A3F360, AddressOf(Waiting()), int32_t(Change::kByThePerson)); }
  void ForgetAll() { Call(s_, pes_fn_140A3EFE0, AddressOf(Waiting())); }
  void Forget(int number) { Call(s_, pes_fn_140A3F050, AddressOf(Waiting()), uint32_t(number)); }
  void BringOnTheOwnMan() { Call(s_, pes_fn_140523390, AddressOf(bench_)); }  // only where a person plays one man all match

  void FirstThatWants(std::initializer_list<void (Coach::*)()> thoughts) {
    for (const auto thought : thoughts) {
      (this->*thought)();
      if (bench_.wanted.count) return;
    }
  }
  static int MinutesOf(Period half) { return match_periods::IsExtraHalf(half) ? 15 : 45; }

  void LookAtTheStoppage() {
    const Play play = ClockOf(MatchRecord()).play;
    const match_steps::Reason why = StoppageOf(MatchRecord()).reason;
    if (play == Play::kRunning) bench_.has_thought_of_plan = 0;
    if (play != Play::kStopped) return;
    if (why == match_steps::Reason::kGoal || why == match_steps::Reason::kBallOut) {
      ChangeWhoHasLeft();
      if (bench_.wanted.count) return ForgetAll();
      Call(s_, pes_fn_1406006D0, AddressOf(bench_));  // another formation, perhaps
      if (Call<float>(s_, pes_fn_140A3C050, MatchRecord() + kMatchClock) == bench_.thought_of_plan_at) bench_.has_thought_of_plan = 1;
    } else if (why == match_steps::Reason::kFoul) {
      Call(s_, pes_fn_140523A10, AddressOf(bench_));  // the goalkeeper was sent off: another one for a man of the field
      ChangeWhoHasLeft();
      if (bench_.wanted.count) ForgetAll();
      ForgetWhoWasSentOff();
    }
  }

  void ForgetWhoWasSentOff() {
    const Changes& waiting = Waiting();
    for (uint32_t k = 0; k < waiting.count;) {
      const Change& change = waiting.change[k];
      if (IsWhole(change) && squad_.ByNumber(change.goes_off).red_card) Forget(change.goes_off), k = 0;
      else ++k;
    }
  }
  static bool IsWhole(const Change& change) { return change.kind != Change::kNone && change.goes_off != kNobody && change.comes_on != kNobody; }

  void SeeWhoIsInForm() {
    int men = 0;
    for (int number = 0; number < squad_.men; ++number) {
      const Man& man = squad_.ByNumber(number);
      if (!IsThere(man) || !man.may_play) continue;
      bench_.best_form = std::max(bench_.best_form, man.form);
      bench_.average_form = float(man.form) + bench_.average_form;
      ++men;
    }
    bench_.average_form = men ? bench_.average_form / float(men) : 0;
  }

  void CountThem(const Change (&made)[6]) {
    for (const Change& change : made) {
      if (!IsWhole(change)) continue;
      if (change.kind == Change::kTired) ++bench_.made_for_tired;
      if (change.kind == Change::kForTheScore) ++bench_.made_for_score;
      Call(s_, pes_fn_1405208E0, AddressOf(bench_));  // one less is left
    }
    ForgetAll();
  }

  bool IsWithTheTeam(int number) {
    const int player = Call<int32_t>(s_, pes_fn_140A3B320, AddressOf(squad_), number);
    return uint32_t(player) < uint32_t(kPlayers) && (Plays(player) || At<uint8_t>(MatchRecord() + kMatchStartsPlaying + player));
  }
  int CaptainsNumber() const { return At<int32_t>(team_ + kTeamSheet + kSheetCaptain); }
  void ChooseCaptain() {
    int best = -1, number = kNobody;
    for (int place = 0; place < kTeamSize; ++place) {
      const Man& man = squad_.At(place);
      if (!IsOnThePitch(place) || squad_.NumberAt(place) >= Squad::kMen || !IsThere(man) || man.overall <= best) continue;
      best = man.overall, number = squad_.NumberAt(place);
    }
    if (number != kNobody) At<int32_t>(bench_.team + kTeamSheet + kSheetCaptain) = number;
  }

  // The second and the third of the six stand in for each other, if there is such a man.
  void ReplaceMissingTakers() {
    constexpr int kKinds = 6, kSecond = 1, kThird = 2;
    const auto taker = [&](uint64_t team, int kind) -> int32_t& { return At<int32_t>(team + kTeamSheet + kSheetTakers + uint64_t(kind) * 4); };
    for (int kind = 0; kind < kKinds; ++kind) {
      if (IsWithTheTeam(taker(team_, kind))) continue;
      int not_him = kNobody;
      if (kind == kSecond || kind == kThird) not_him = Call<int32_t>(s_, pes_fn_140A3B000, AddressOf(squad_), taker(team_, kind == kThird ? kSecond : kThird));
      const int place = Call<int32_t>(s_, pes_fn_140A621F0, bench_.teams, kind, bench_.side, not_him);
      if (place < kTeamSize) taker(bench_.team, kind) = squad_.NumberAt(place);
    }
  }

  // Whoever has just scored stays on. Ahead, he needs no other man for the score.
  void ThinkAgainAfterGoal(const Event& goal) {
    constexpr int kGoals = 0;
    const Changes& waiting = Waiting();
    if (!waiting.count) return;
    for (uint32_t k = 0; k < waiting.count; ++k) {
      const Change& change = waiting.change[k];
      if (!IsWhole(change) || change.kind == Change::kByThePerson || goal.scorers_side != bench_.side || goal.scorers_number != change.goes_off) continue;
      Forget(change.goes_off);
      break;
    }
    const Statistics statistics = HisStatistics();
    if (goal.side_that_scored == bench_.side && Goals(s_, statistics, bench_.side) > Goals(s_, statistics, !bench_.side)) {
      Call(s_, pes_fn_140A3F130, AddressOf(Waiting()), int32_t(Change::kForTheScore));
      return;
    }
    for (int number = 0; number < squad_.men; ++number) {
      const Man& man = squad_.ByNumber(number);
      if (IsThere(man) && man.may_play && HasPlayed_INF(number)) bench_.most_goals = std::max(bench_.most_goals, uint32_t(CountOfMan(number, kGoals)));
    }
  }

  // --- What he sees

  struct TiredMan {
    int32_t place;
    float score;
  };

  Period ThePeriod() const { return ClockOf(MatchRecord()).period; }
  uint32_t ChangesLeft() const { return At<uint8_t>(bench_.team + kTeamChangesLeft); }
  bool HelpsThePerson() const { return At<int32_t>(team_ + kTeamSheet + kSheetHelp) != 0; }
  Statistics HisStatistics() const { return Statistics(At<uint64_t>(bench_.teams + kTeamsBallEvents)); }
  int CountOfSide(int side, int what) {
    constexpr int kInAll = 5;
    return Call<int32_t>(s_, pes_fn_1408C8F50, HisStatistics().Of(side), what, kInAll);
  }
  uint64_t StatisticsOfMan(int number) const {
    constexpr uint64_t kMen = 0x64D8, kManBytes = 0x2134;
    return HisStatistics().Of(bench_.side) + kMen + uint64_t(number) * kManBytes;
  }
  int CountOfMan(int number, int what) {
    constexpr int kInAll = 5;
    return Call<int32_t>(s_, pes_fn_1408CA920, StatisticsOfMan(number), what, kInAll);
  }
  bool HasPlayed_INF(int number) const {
    constexpr uint64_t kPlayedSince = 0x18EC;
    return At<int8_t>(StatisticsOfMan(number) + kPlayedSince) != -1;
  }

  Readiness HisReadiness() {
    if (IsPlayedByAPerson(s_, bench_.side)) return Readiness(At<int32_t>(bench_.team + kTeamAutomaticChanges));
    const uint8_t setting = At<uint8_t>(bench_.team + kTeamReadiness);
    return setting == 0 ? Readiness::kLate : setting == 1 ? Readiness::kUsual : Readiness::kEarly;
  }

  // The minute of the last message of the clock.
  uint32_t LastMinute() {
    constexpr int kMinuteMessage = 6, kNoMessage = 0x37;
    constexpr uint64_t kMinute = 0x0C;
    const uint64_t message = Call<uint64_t>(s_, pes_fn_140A3E940, At<uint64_t>(bench_.teams + kTeamsBallEvents), kMinuteMessage);
    return At<int32_t>(message) == kNoMessage ? 0 : At<uint8_t>(message + kMinute);
  }

  bool IsThere(const Man& man) { return Call<bool>(s_, pes_fn_140A3B520, AddressOf(man)); }
  int PlayerAt(int place) const { return bench_.side * kTeamSize + place; }
  bool IsOnThePitch(int place) const { return Plays(PlayerAt(place)); }
  bool CanChange(int place) { return Call<bool>(s_, pes_fn_140520350, AddressOf(squad_), place, Pads()); }
  bool IsWanted(int number) { return Call<bool>(s_, pes_fn_140A3F390, AddressOf(bench_.wanted), number); }
  bool IsOwnMan(const Man& man) const { return IsSameMan(man.identity, At<uint64_t>(Pads() + kPadsOwnMan)); }
  Position PositionOf(int place, int phase) {
    constexpr int kPresentPlan = 3;
    return Position(Call<int32_t>(s_, pes_fn_1408C51B0, team_ + kTeamSheet, place, phase, kPresentPlan));
  }
  int StaminaOf(int player) { return Call<uint8_t>(s_, pes_fn_140A58550, Call<uint64_t>(s_, pes_fn_140A489F0, Main(), player)); }

  bool IsMatchWinnerAt(int place) {
    constexpr int kGoals = 0, kAssists = 4;
    const int number = squad_.NumberAt(place);
    if (number >= Squad::kMen) return false;
    return IsMatchWinner({.his_goals = CountOfMan(number, kGoals), .his_assists = CountOfMan(number, kAssists), .team_goals = CountOfSide(bench_.side, kGoals),
                          .team_assists = CountOfSide(bench_.side, kAssists), .most_goals = int(bench_.most_goals)});
  }

  uint32_t FindTheTired(TiredMan (&tired)[kTeamSize]) {
    constexpr float kNotTired = 10000;
    constexpr int kForm = 0x37;
    constexpr uint64_t kByScore = 0x142132000;  // PES's comparison
    const bool may_change_own_man = !Call<bool>(s_, pes_fn_140A3F570, Rules());
    uint32_t count = 0;
    for (TiredMan& man : tired) man = {.place = kNobody, .score = 0};
    for (int place = 0; place < kTeamSize; ++place) {
      tired[place].score = kNotTired;
      const Man& man = squad_.At(place);
      const Role role = At<Role>(team_ + kTeamRoles + uint64_t(place) * 4);
      if (!IsOnThePitch(place) || !CanChange(place) || IsWanted(squad_.NumberAt(place)) || role <= Role::kCentreBack) continue;
      if ((!may_change_own_man && IsOwnMan(man)) || IsMatchWinnerAt(place)) continue;
      const Tiredness limit = WhenTired({.role = role, .readiness = HisReadiness(), .is_players_own_man = IsOwnMan(man),
                                         .form = Call<uint8_t>(s_, pes_fn_140A61E70, bench_.teams, bench_.side, place, kForm), .best_form = bench_.best_form});
      const int stamina = StaminaOf(PlayerAt(place));
      if (stamina <= limit.stamina_at_most) tired[count++] = {.place = place, .score = float(stamina) + float(limit.score)};
    }
    Call(s_, pes_fn_141E53540, AddressOf(tired), uint64_t{count}, uint64_t{sizeof(TiredMan)}, kByScore);
    return count;
  }

  static bool WillDo(const Rated& he, Change::Kind why) {
    switch (why) {
      case Change::kTired:
      case Change::kForTheScore: return he.can_play_there || he.line_by_ability;
      case Change::kForAGoalkeeper: return he.can_play_there;
      default: return true;
    }
  }

  // The man for whom he would come on best.
  Swap BestSwapFor(int bench_place) {
    constexpr int kGoals = 0, kInAttack = 1, kPlaysWell = 2;
    Swap best;
    const Man& he = squad_.At(bench_place);
    if (!IsThere(he) || !he.may_play || !CanChange(bench_place) || IsWanted(squad_.NumberAt(bench_place))) return best;
    const bool is_super_sub = (he.skills & kSuperSub) != 0;
    if (is_super_sub && ThePeriod() < Period::kSecondHalf) return best;
    for (int place = 0; place < kTeamSize; ++place) {
      const Position needed = PositionOf(place, kInAttack);
      const Man& man = squad_.At(place);
      if (needed <= Position::kDefensiveMidfielder || !IsOnThePitch(place) || !IsThere(man) || man.unknown_120 || !CanChange(place)) continue;
      if (IsWanted(squad_.NumberAt(place)) || IsOwnMan(man) || CountOfMan(squad_.NumberAt(place), kGoals)) continue;
      if (he.can_play[int(needed)] < kPlaysWell || man.form == bench_.best_form) continue;
      const Exchange men = {.comes_on_form = he.form, .goes_off_form = man.form, .best_form = bench_.best_form, .comes_on_rating = he.rating[int(needed)],
                            .goes_off_rating = man.rating[int(needed)], .comes_on_as_super_sub = is_super_sub, .stamina = StaminaOf(PlayerAt(place))};
      const int value = ValueOfComingOn(men), stays = ValueOfStayingOn(men);
      if (stays <= value && value > best.value)
        best = {.bench_place = bench_place, .place = place, .form = he.form, .value = value, .gain = value - stays, .is_super_sub = is_super_sub};
    }
    return best;
  }

  PesState& s_;
  Bench& bench_;
  const Squad& squad_;
  uint64_t team_;
};

}  // namespace pes::computer_coach
