// The tick of PES's judge: a pending foul, the advantage, the whistle, the ball out of play. Reads what advantage.hpp asks for out of PES's match. Everything here knows PES's calling
// convention and addresses; nothing else in this directory does. What is known of them: docs/re/pes-re-duels-fouls.md 3.
#include <algorithm>
#include <cmath>

#include "../ball_flight/pes_memory.hpp"
#include "../pending_foul.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "advantage.hpp"

// PES's functions these call.
#define PES_FUNCTIONS(X)                                                                                                                      \
  X(14050CD70) X(140A489D0) X(140A3AF90) X(140A73E20) X(140A48A30) X(14050F7E0) X(140A81B70) X(140A81B30) X(140A3E190) X(14050F580) X(140A48910) X(140A6E0F0)          \
  X(140A60530) X(140A48A10) X(140A57800) X(140A6CBD0) X(140A6A3B0) X(14050E110) X(14050E020) X(14050E320) X(14050EC90) X(14050B2D0)          \
  X(14050B0E0) X(1405B89F0) X(14050DF20) X(140A627E0) X(140A62EA0) X(140A489F0) X(141E532E0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::referee;
using pes::At;
using pes::Call;

enum { RCX = 1 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kMainBall = 0x40, kMainMatch = 0x270, kMainShootOut = 0x310, kMainField = 0x2AA8;
constexpr uint64_t kMatchPeriod = 0x1168, kMatchFrame = 0x1198;
constexpr int kPeriodShootOut = 9;
constexpr uint64_t kFieldHalfLength = 0x00, kFieldHalfGoal = 0x08, kFieldGoalHeight = 0x0C;
constexpr uint64_t kBallCrossedAt = 0x27B8, kBallState = 0x2920;  // x where it went over the goal line
constexpr int kBallState4 = 4;
constexpr uint64_t kJudgeHoldLeft = 0x10, kJudgeFouler = 0x14, kJudgeVictim = 0x18, kJudgeFoulKind = 0x28, kJudgeDiver = 0x48, kJudgeTeams = 0x3B8;
constexpr uint64_t kJudgeBytes = 0x3C0;
constexpr uint64_t kJudgePending = 0x08, kJudgeAdvantage = 0x0C;  // is there one; logic frames the advantage still lasts
constexpr uint64_t kJudgeFoul = 0x14, kJudgeWavedOn = 0x58;       // two records of a foul: the pending one, and the one the advantage is for
constexpr uint64_t kFoulFouler = 0x00, kFoulVictim = 0x04, kFoulKind = 0x14, kFoulOffsideDegree = 0x3C;
constexpr uint64_t kJudgeUnknownA0 = 0xA0;                        // INF: a player, 255 for nobody
constexpr uint64_t kJudgeOthersHaveIt = 0xC4, kJudgeBallOut = 0xCC;
constexpr uint64_t kRecordCalledBack = 0x50, kRecordWhistled = 0xD08;
constexpr uint64_t kAnalysisSpares = 0x251F8;                     // two bytes: a goalkeeper has the ball safe (INF)
constexpr uint64_t kTeamAttacks = 0x254, kTeamManForTheBall = 0x78;
constexpr uint64_t kInfoState = 0x20, kEventFrame = 0x10;
constexpr int kAiShoots = 10, kInfoState25 = 25;
// The match's record: the whistle and the moments PES keeps for its replays.
constexpr uint64_t kJudgeRecord = 0x3C0;
constexpr uint64_t kRecordBytes = 0xD10;
// What a whistle writes besides, by PES's own functions: a word of its packer's, and a flag of the mode's controller.
constexpr uint64_t kPackersWord = 0x15B42757C, kModeController = 0x143704E38, kControllerWhistle = 0x82;
constexpr uint64_t kTeamsAnalysis = 0x18, kTeamsBallEvents = 0xE0, kAnalysisBallExpected = 0x2482C;
constexpr uint64_t kTeamPlaceKinds = 0x4C00;
constexpr int kGoalkeeper = 0, kVictimState3 = 3;  // INF: he holds the ball
constexpr uint64_t kEventPlayer = 0x04, kEventBall = 0x50;  // his side first
constexpr uint64_t kAiState = 1;
constexpr uint8_t kAiState17 = 17;
constexpr uint64_t kMotionX = 0x55C, kMotionZ = 0x564;
constexpr int kTeamSize = 11, kPlayers = 2 * kTeamSize;

uint64_t Main() { return At<uint64_t>(kMatchMain); }
bool IsPlayer(int number) { return number >= 0 && number < kPlayers; }
int SideOf(int number) { return IsPlayer(number) && number >= kTeamSize; }
Point PointAt(uint64_t vector) { return {At<float>(vector), At<float>(vector + 8)}; }

// A yellow card PES keeps for the next stoppage when a foul is waved on.
struct LateCard {
  uint8_t waits;
  int32_t fouler, victim;
  int32_t foulers_pad, victims_pad;
  uint32_t moment;  // of the replay
  uint32_t frame;
};
constexpr uint64_t kJudgeLateCard = 0xA8;
static_assert(sizeof(LateCard) == 0x1C);

struct Judge {
  uint64_t at;
  int Fouler() const { return At<int32_t>(at + kJudgeFouler); }
  int Victim() const { return At<int32_t>(at + kJudgeVictim); }
  int FoulKindNumber() const { return At<int32_t>(at + kJudgeFoulKind); }
  uint64_t Teams() const { return At<uint64_t>(at + kJudgeTeams); }
};

void ForgetLateCard(const Judge& judge) {
  LateCard& card = At<LateCard>(judge.at + kJudgeLateCard);
  card.waits = 0, card.fouler = card.victim = 255;
  card.foulers_pad = card.victims_pad = 24, card.moment = card.frame = 0;
}

bool OnTheGoalkeeper(PesState& s, const Judge& judge) {
  const int side = !SideOf(judge.Fouler()), place = IsPlayer(judge.Victim()) ? judge.Victim() % kTeamSize : 0;
  const uint64_t squad = Call<uint64_t>(s, pes_fn_140A489D0, Main(), side);
  const uint64_t man = Call<uint64_t>(s, pes_fn_140A3AF90, squad, judge.Victim());
  if (At<int32_t>(Call<uint64_t>(s, pes_fn_140A73E20, man)) != kVictimState3) return false;
  return At<int32_t>(Call<uint64_t>(s, pes_fn_140A48A30, Main(), side) + kTeamPlaceKinds + 4 * place) == kGoalkeeper;
}

// Whether the foul is mild enough for what play promises. A yellow card is kept for the next stoppage.
bool MildEnough(PesState& s, const Judge& judge, bool already_waved_on) {
  constexpr uint8_t kDown[] = {0x10, 0x11, 0x50, 0x52, 0x57};  // his action: staggering, falling and the like
  constexpr uint64_t kManCards = 0x00;  // INF
  pes::PendingFoul& foul = At<pes::PendingFoul>(judge.at + kJudgeFoul);
  const Severity severity = Severity(foul.level);
  const uint64_t squad = Call<uint64_t>(s, pes_fn_140A489D0, Main(), SideOf(foul.fouler));
  const bool is_booked = At<uint8_t>(Call<uint64_t>(s, pes_fn_140A3AF90, squad, foul.fouler) + kManCards) != 0;
  const uint8_t action = At<uint8_t>(Call<uint64_t>(s, pes_fn_140A48910, Main(), foul.victim) + kAiState);
  const Asks asks = WhatWavingOnTakes(severity, foul.restart == pes::kPenalty, is_booked, std::ranges::find(kDown, action) != std::end(kDown));
  if (asks == Asks::kNever || asks == Asks::kAnything) return asks == Asks::kAnything;
  if (Call<int8_t>(s, pes_fn_14050F7E0, judge.Teams(), judge.at + kJudgeFoul, asks == Asks::kClearChance, already_waved_on) <= 0) return false;
  if (severity == Severity::kYellow) {
    LateCard& card = At<LateCard>(judge.at + kJudgeLateCard);
    const uint64_t kept = Call<uint64_t>(s, pes_fn_140A81B70, pes::KeptMoments(judge.at), foul.moment);
    card = {.waits = 1, .fouler = foul.fouler, .victim = foul.victim, .foulers_pad = foul.foulers_pad, .victims_pad = foul.victims_pad,
            .moment = kept ? Call<uint32_t>(s, pes_fn_140A81B30, pes::KeptMoments(judge.at), kept) : pes::KeepThisMoment(s, judge.at, pes_fn_140A81B30),
            .frame = foul.frame};
    if (!kept) foul.moment = card.moment;
  }
  return true;
}

Chase ChaseOf(PesState& s, const Judge& judge, int fouled, int fouling, uint64_t event) {
  const uint64_t him = Call<uint64_t>(s, pes_fn_140A48A10, Main(), fouled), other = Call<uint64_t>(s, pes_fn_140A48A10, Main(), fouling);
  const Point ball = PointAt(Call<uint64_t>(s, pes_fn_140A57800, At<uint64_t>(Main() + kMainBall)));
  float touched[4] = {};
  Call(s, pes_fn_140A6CBD0, event + kEventBall, reinterpret_cast<uint64_t>(touched));
  return {.fouled = PointAt(him + kMotionX),
          .fouling = PointAt(other + kMotionX),
          .ball = ball,
          .ball_when_touched = {touched[0], touched[2]},
          .ball_expected = PointAt(At<uint64_t>(At<uint64_t>(judge.Teams()) + kTeamsAnalysis) + kAnalysisBallExpected)};
}

bool PlaysAdvantage(PesState& s, const Judge& judge) {
  const PendingFoul foul = {.kind = FoulKind(judge.FoulKindNumber()),
                            .hold = Call<uint16_t>(s, pes_fn_14050CD70, judge.at),
                            .hold_left = At<uint32_t>(judge.at + kJudgeHoldLeft),
                            .on_a_diver = At<uint8_t>(judge.at + kJudgeDiver) != 0};
  if (!MayWaveOn(foul)) return false;
  if (foul.kind == FoulKind::kDirect && OnTheGoalkeeper(s, judge)) return false;
  if (!MildEnough(s, judge, false)) return false;

  const uint64_t event = Call<uint64_t>(s, pes_fn_140A3E190, At<uint64_t>(At<uint64_t>(judge.Teams()) + kTeamsBallEvents), 0);
  const int side = SideOf(judge.Fouler());
  const int fouled = Call<int32_t>(s, pes_fn_14050F580, judge.Teams(), !side, 0), fouling = Call<int32_t>(s, pes_fn_14050F580, judge.Teams(), side, 0);
  if (!IsPlayer(fouled)) return false;
  if (!IsPlayer(fouling)) return true;
  const uint8_t ai_state = At<uint8_t>(Call<uint64_t>(s, pes_fn_140A48910, Main(), fouled) + kAiState);
  if (ai_state == kAiState17 || Call<bool>(s, pes_fn_140A6E0F0, int8_t(ai_state))) return false;  // he is in no state to use it

  const LastBallEvent last = KindOfBallEvent(At<uint32_t>(event));
  const bool theirs = last == LastBallEvent::kNeutral ||
                      (last == LastBallEvent::kPlayed && Call<bool>(s, pes_fn_140A60530, event + kEventPlayer) && At<int32_t>(event + kEventPlayer) != side);
  if (!theirs) {
    ForgetLateCard(judge);
    return false;
  }
  return FouledSideIsNearer(ChaseOf(s, judge, fouled, fouling, event));
}

uint64_t Match() { return At<uint64_t>(Main() + kMainMatch); }
uint64_t Ball() { return At<uint64_t>(Main() + kMainBall); }
uint64_t Team(PesState& s, int side) { return Call<uint64_t>(s, pes_fn_140A48A30, Main(), side); }
float AttacksTowards(PesState& s, int side) { return At<int8_t>(Team(s, side) + kTeamAttacks); }
int BallOwner(PesState& s, uint64_t teams) { return Call<int32_t>(s, pes_fn_140A627E0, teams, 0); }
uint64_t NewestEvent(PesState& s, uint64_t teams) { return Call<uint64_t>(s, pes_fn_140A3E190, At<uint64_t>(teams + kTeamsBallEvents), 0); }

// A foul as the judge keeps it.
struct Foul {
  uint64_t at;
  int Side() const { return SideOf(At<int32_t>(at + kFoulFouler)); }
  int VictimsSide() const { return SideOf(At<int32_t>(at + kFoulVictim)); }
  FoulKind Kind() const { return FoulKind(At<int32_t>(at + kFoulKind)); }
};

// Whether the ball, left alone, goes into the goal this side attacks.
bool HeadsForGoal(PesState& s, int side) {
  const uint64_t field = At<uint64_t>(Main() + kMainField);
  const float towards = AttacksTowards(s, side);
  for (const auto& sample : At<pes::ball_flight::BallTrack>(Ball()).sample) {
    const auto& [x, y, z] = sample.position;
    if (towards * x <= At<float>(field + kFieldHalfLength)) continue;
    return std::abs(z) < At<float>(field + kFieldHalfGoal) && y < At<float>(field + kFieldGoalHeight);
  }
  return false;
}

bool Waits(PesState& s, const Judge& judge, const Foul& foul) {
  const uint64_t teams = At<uint64_t>(judge.Teams()), event = NewestEvent(s, teams);
  const int side = !foul.Side(), owner = BallOwner(s, teams);
  const int man = IsPlayer(owner) ? owner : At<int32_t>(Team(s, side) + kTeamManForTheBall);
  const bool about_to_shoot = IsPlayer(man) && (At<uint8_t>(Call<uint64_t>(s, pes_fn_140A48910, Main(), man) + kAiState) == kAiShoots ||
                                                At<int32_t>(Call<uint64_t>(s, pes_fn_140A489F0, Main(), man) + kInfoState) == kInfoState25);
  constexpr uint32_t kShot = 5;
  return WhistleWaits(foul.Kind(), At<int32_t>(foul.at + kFoulOffsideDegree),
                      {.since_last_event = At<uint32_t>(Match() + kMatchFrame) - At<uint32_t>(event + kEventFrame),
                       .heads_for_goal = HeadsForGoal(s, side),
                       .shot = At<uint32_t>(event) == kShot,
                       .about_to_shoot = about_to_shoot});
}

bool KeeperHasIt(uint64_t teams, int owner, int side) {
  const uint64_t spares = At<uint64_t>(teams + kTeamsAnalysis) + kAnalysisSpares;
  return At<int32_t>(Ball() + kBallState) == kBallState4 && (At<uint8_t>(spares) || At<uint8_t>(spares + 1)) && IsPlayer(owner) && SideOf(owner) == side;
}

float DistanceTo(Point p, uint64_t man) {
  const Point at = PointAt(man + kMotionX);
  const float x = at.x - p.x, z = at.z - p.z;
  return std::sqrt(z * z + x * x);
}

// Whether the advantage waved on is still one.
bool StillAnAdvantage(PesState& s, const Judge& judge, const Foul& foul) {
  const uint64_t teams = At<uint64_t>(judge.Teams());
  const int side = foul.Side(), owner = BallOwner(s, teams);
  if (IsPlayer(owner) && SideOf(owner) == side) {
    At<uint8_t>(judge.at + kJudgeOthersHaveIt) = 1;
    return false;
  }
  if (KeeperHasIt(teams, owner, !side)) return true;
  if (!MildEnough(s, judge, true)) return false;
  const uint64_t event = NewestEvent(s, teams);
  const uint32_t number = At<uint32_t>(event);
  constexpr uint32_t kLastOfAPlayer = 7;
  if (Call<bool>(s, pes_fn_140A60530, event + kEventPlayer) && At<int32_t>(event + kEventPlayer) == side && number >= 1 && number <= kLastOfAPlayer) return false;
  const int fouled = Call<int32_t>(s, pes_fn_14050F580, judge.Teams(), !side, 1), fouling = Call<int32_t>(s, pes_fn_14050F580, judge.Teams(), side, 1);
  if (!IsPlayer(fouled)) return false;
  if (!IsPlayer(fouling) || !LooksAtTheRace(number)) return true;
  const uint64_t him = Call<uint64_t>(s, pes_fn_140A48A10, Main(), fouled), other = Call<uint64_t>(s, pes_fn_140A48A10, Main(), fouling);
  const Point ball = PointAt(Call<uint64_t>(s, pes_fn_140A57800, Ball())), expected = PointAt(At<uint64_t>(teams + kTeamsAnalysis) + kAnalysisBallExpected);
  return !OtherSideWinsIt({.fouled_to_ball = DistanceTo(ball, him),
                           .fouling_to_ball = DistanceTo(ball, other),
                           .fouled_to_expected = DistanceTo(expected, him),
                           .fouling_to_expected = DistanceTo(expected, other)},
                          At<uint32_t>(judge.at + kJudgeAdvantage));
}

struct Tick {
  PesState& s;
  Judge judge;
  uint64_t record = At<uint64_t>(judge.at + kJudgeRecord);
  Foul pending{judge.at + kJudgeFoul}, waved_on{judge.at + kJudgeWavedOn};
  uint8_t& is_pending = At<uint8_t>(judge.at + kJudgePending);
  uint32_t& advantage = At<uint32_t>(judge.at + kJudgeAdvantage);  // logic frames it still lasts
  uint32_t& hold = At<uint32_t>(judge.at + kJudgeHoldLeft);

  void Whistle(const Foul& foul) {
    Call(s, pes_fn_14050EC90, judge.at, foul.at);
    At<uint8_t>(record + kRecordCalledBack) = foul.at == waved_on.at;
  }
  void Forget() { advantage = hold = 0, is_pending = 0; }

  // The ball went over a side's goal line; a goal for the fouled side beats the foul.
  void OverTheGoalLine() {
    if (const uint64_t shoot_out = At<uint64_t>(Main() + kMainShootOut); shoot_out && Match() && At<int32_t>(Match() + kMatchPeriod) == kPeriodShootOut) {
      if (const uint32_t side = Call<uint32_t>(s, pes_fn_140A6A3B0, shoot_out); side < 2) Call(s, pes_fn_14050E110, judge.at, side);
      return;
    }
    const auto attacked_by = [&](int side) {
      return !(AttacksTowards(s, side) * At<float>(Ball() + kBallCrossedAt) <= At<float>(At<uint64_t>(Main() + kMainField) + kFieldHalfLength));
    };
    if (!advantage && !is_pending) return Call(s, pes_fn_14050E110, judge.at, int(!attacked_by(0)));
    const bool offside = !advantage && pending.Kind() == FoulKind::kOffside;  // asked now: the whistle clears the advantage
    const Foul& foul = advantage ? waved_on : pending;
    const int side = !foul.Side();
    if (attacked_by(side)) {
      Call(s, pes_fn_14050E110, judge.at, side);
      return Forget();
    }
    Whistle(foul);
    if (offside) Call(s, pes_fn_14050B2D0, judge.at);
  }

  void Out(void (*restart)(PesState&)) {
    if (advantage) Whistle(waved_on);
    else if (is_pending) Whistle(pending);
    else Call(s, restart, judge.at);
  }

  void InPlay() {
    Call(s, pes_fn_1405B89F0, judge.at);  // a dive
    Call(s, pes_fn_14050DF20, judge.at);  // an offside
    const uint32_t ticks_per_second = Call<uint32_t>(s, pes_fn_141E532E0);
    bool just_waved_on = false;
    if (is_pending) {
      if (advantage) {  // another foul ends it
        advantage = hold = 0;
        is_pending = 1;
      } else if (PlaysAdvantage(s, judge)) {
        advantage = ticks_per_second * kLasts_s;
        Call(s, pes_fn_14050B0E0, waved_on.at, pending.at);
        hold = 0, is_pending = 0;
        just_waved_on = true;
      }
    }
    if (advantage) return Advantage(ticks_per_second, just_waved_on);
    if (!is_pending) return;
    if (hold) --hold;
    if (hold || Waits(s, judge, pending)) return;
    Whistle(pending);
    if (!IsPlayer(At<int32_t>(judge.at + kJudgeUnknownA0))) At<uint8_t>(record + kRecordWhistled) = 1;
  }

  void Advantage(uint32_t ticks_per_second, bool just_waved_on) {
    const uint64_t teams = At<uint64_t>(judge.Teams()), event = NewestEvent(s, teams);
    const int owner = BallOwner(s, teams), side = !waved_on.Side();
    constexpr uint32_t kLastPlayed = 5;
    const bool just_played = At<uint32_t>(event) >= 1 && At<uint32_t>(event) <= kLastPlayed && At<uint32_t>(Match() + kMatchFrame) - At<uint32_t>(event + kEventFrame) == 1 &&
                             SideOf(Call<int32_t>(s, pes_fn_140A62EA0, teams, At<uint64_t>(event + kEventPlayer))) == side;
    advantage = TimeLeft(advantage, ticks_per_second, IsPlayer(owner) && SideOf(owner) == waved_on.VictimsSide(), just_played);
    if (!StillAnAdvantage(s, judge, waved_on)) {
      if (Waits(s, judge, waved_on)) return;
      Whistle(waved_on);
      At<uint8_t>(record + kRecordWhistled) = 1;
    } else if (!just_waved_on && (!advantage || KeeperHasIt(teams, owner, side))) {
      Forget();
    }
  }
};

// (judge)
void Update(PesState& s) {
  Tick tick{s, {s.gpr[RCX]}};
  uint32_t& ball_out = At<uint32_t>(tick.judge.at + kJudgeBallOut);
  enum { kGoalLine = 1, kBehindTheGoalLine = 2, kTouchLine = 3 };
  switch (ball_out) {
    case kGoalLine: tick.OverTheGoalLine(); break;
    case kBehindTheGoalLine: tick.Out(pes_fn_14050E020); break;
    case kTouchLine: tick.Out(pes_fn_14050E320); break;
    default: tick.InPlay();
  }
  ball_out = 0;
}

}  // namespace

PES_REPLACE(14050B490, Update, {s.gpr[RCX], kJudgeBytes}, {pes::At<uint64_t>(s.gpr[RCX] + kJudgeRecord), kRecordBytes},
            {kPackersWord, 4}, {pes::At<uint64_t>(kModeController) + kControllerWhistle, 1})
