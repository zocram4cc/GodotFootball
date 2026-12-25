// Where PES runs the match's clock, ends a half and begins the next one. Everything here knows PES's calling convention and addresses; nothing else
// in this directory does. What is known of them: docs/re/pes-re-A6Writers.md.
#include <cmath>
#include <cstring>

#include "../match_controller.hpp"
#include "../pes_replace.hpp"
#include "clock.hpp"
#include "final_whistle.hpp"
#include "periods.hpp"

// PES's functions these call.
#define PES_FUNCTIONS(X)                                                                                                                      \
  X(14042A7B0) X(140429450) X(140443E30) X(140444570) X(140444A20) X(140445210) X(1404455F0) X(1404537B0) X(140479880) X(140481FF0)        \
  X(14050B2B0) X(14050C3C0) X(14050C3E0) X(1408BD940) X(1408C9DF0) X(140A3C050) X(140A3C070) X(140A3C180) X(140A3CBC0)        \
  X(140A3CDA0) X(140A3E190) X(140A3E840) X(140A489D0) X(140A48A10) X(140A48A30) X(140A57450) X(140A60530) X(140A627E0) X(140A62E40)        \
  X(140A62EE0) X(140A688C0) X(140A6BF50) X(140A6C6D0) X(140A6CF70) X(141B985E0) X(141E532D0) X(141E532E0) X(141F159F0) X(141F15A00) X(141F15F00)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::match_periods;
using namespace pes::controller;
using pes::At;
using pes::Call;
using pes::match_steps::Reason;
using pes::restart::Restart;

enum { RCX = 1, RDX = 2 };

float FramesPerSecond(PesState& s) { return Call<float>(s, pes_fn_141E532D0); }
uint32_t WholeFramesPerSecond(PesState& s) { return Call<uint32_t>(s, pes_fn_141E532E0); }
float TimeOf(PesState& s, uint64_t clock) { return Call<float>(s, pes_fn_140A3C050, clock); }  // played and stopped together
template <typename T>
uint64_t AddressOf(const T& it) { return reinterpret_cast<uint64_t>(&it); }

// --- The clock

Speed SpeedOf(uint64_t rules) {
  constexpr uint64_t kRulesSpeed = 0x58;
  return {.minutes = At<float>(rules + kRulesSpeed), .unknown_5C = At<float>(rules + kRulesSpeed + 4), .unknown_60 = At<float>(rules + kRulesSpeed + 8)};
}

bool SomebodyChanges(PesState& s) {
  constexpr uint64_t kCarryingOut = 0x11BD, kWaitingChanges = 0x90;
  if (!At<uint8_t>(MatchRecord() + kCarryingOut)) return false;
  for (const int side : {0, 1})
    if (At<int32_t>(Call<uint64_t>(s, pes_fn_140A48A30, Main(), side) + kWaitingChanges)) return true;
  return false;
}

uint16_t FramesToAdd(PesState& s) {
  constexpr uint8_t kLastPlacement = 0x13;
  constexpr uint64_t kTreatment_INF = 0x1378;
  const uint64_t match = MatchRecord();
  const Clock& clock = ClockOf(match);
  const Interruption stop = {.reason = StoppageOf(match).reason,
                             .restart = StoppageOf(match).restart,
                             .is_placing = clock.place_step == kLastPlacement,
                             .brings_change = SomebodyChanges(s),
                             .is_treatment = At<int32_t>(match + kTreatment_INF) == 1};
  return FramesAdded(stop, clock.period, TimeOf(s, match + kMatchClock), clock.added, WholeFramesPerSecond(s));
}

// The taker has half a minute; the last five seconds are counted down before his eyes.
void ShowCountdown(PesState& s, uint64_t controller) {
  constexpr uint64_t kIsShown = 0x5804, kShow = 0x08, kHide = 0x10;
  constexpr uint32_t kTakerHas_s = 30;
  constexpr float kShownFrom_s = 5, kRounding = 0.5f;
  const uint64_t match = MatchRecord();
  const Reason reason = StoppageOf(match).reason;
  if (ClockOf(match).play == Play::kRunning) {
    if (!At<uint8_t>(controller + kIsShown)) return;
    At<uint8_t>(controller + kIsShown) = 0;
    CallOf(s, Call<uint64_t>(s, pes_fn_1408BD940), kHide);
  } else if (ClockOf(match).play == Play::kAwaitsKick && reason != Reason::kMatchBegins && reason != Reason::kShootOut) {
    const uint32_t left = WholeFramesPerSecond(s) * kTakerHas_s - uint32_t(ClockOf(match).frames.taker_is_free);
    if (left >= uint32_t(int64_t(FramesPerSecond(s) * kShownFrom_s + kRounding))) return;
    At<uint8_t>(controller + kIsShown) = 1;
    CallOf(s, Call<uint64_t>(s, pes_fn_1408BD940), kShow, left);
  }
}

// (controller): once in a frame, after the step
void RunClock(PesState& s) {
  constexpr uint64_t kTakerIsFree = 0x27DB, kFramesPlayed = 0x1436F09D8;
  const uint64_t controller = s.gpr[RCX], own = controller + kClock, rules = Rules();
  Clock& clock = OwnClock(controller);
  Call(s, pes_fn_140A3CDA0, AddressOf(clock.frames), int32_t(clock.play), At<uint8_t>(controller + kTakerIsFree) != 0);
  if (IsTraining(s) || IsDrill(s)) return;
  const float units = UnitsPerFrame(SpeedOf(rules), FramesPerSecond(s));
  if (const uint16_t frames = FramesToAdd(s)) clock.added = NoMoreThanTheMost(units * float(frames) + clock.added);
  ShowCountdown(s, controller);
  if (!Call<bool>(s, pes_fn_140A6BF50, MatchRecord(), 0)) return;
  if (clock.play == Play::kRunning) {
    Call(s, pes_fn_140A3CBC0, own, Call<float>(s, pes_fn_140A3C070, own) + units);
    ++At<int32_t>(kFramesPlayed);
  } else if ((clock.play == Play::kStopped || clock.play == Play::kAwaitsKick) && IsHalf(clock.period)) {
    clock.stopped = kStoppedPerFrame_units + clock.stopped;
    clock.added = NoMoreThanTheMost(kStoppedPerFrame_units + clock.added);
  }
}

// --- The end of a half

constexpr uint64_t kTeamsAnalysis = 0x18, kTeamsBallEvents = 0xE0, kEventsLastTouched = 0x180700, kTeamForward = 0x254, kTeamHasBall = 0x255;
constexpr uint64_t kMainBall = 0x40, kMainField = 0x2AA8;
constexpr uint64_t kBallNow = 0x88, kBallMoves = 0x2948, kBallBefore = 0x2954, kBallState = 0x2920;

struct Identity {
  int32_t side, number;
};

// (judge): has the half lasted long enough, and is this the moment?
class LookForTheEnd {
 public:
  LookForTheEnd(PesState& s, uint64_t judge)
      : s_(s), judge_(judge), match_(MatchRecord()), teams_(At<uint64_t>(At<uint64_t>(judge + kJudgeTeams))), events_(At<uint64_t>(teams_ + kTeamsBallEvents)),
        analysis_(At<uint64_t>(teams_ + kTeamsAnalysis)), ball_(At<uint64_t>(Main() + kMainBall)) {}

  bool Answer() {
    constexpr uint64_t kPendingFoul = 0x08, kWaiting = 0xD0;
    const Clock& clock = ClockOf(match_);
    if (!IsTimeUp(TimeOf(s_, match_ + kMatchClock), clock.added, IsExtraHalf(clock.period))) return false;
    if (KickerIsTurning() || At<uint8_t>(judge_ + kPendingFoul)) return false;
    return IsMomentToEnd(Look(), At<Waiting>(judge_ + kWaiting));
  }

 private:
  static constexpr uint64_t kJudgeTeams = 0x3B8, kJudgeNext = 0x3C0;

  // INF: the man who last touched the ball turns with it in a set piece
  bool KickerIsTurning() {
    constexpr int kSetPiece_INF = 4;
    constexpr uint64_t kSetPieceA = 0x251F8, kSetPieceB = 0x251F9;
    constexpr float kLooksAhead_s = 0.6944444179534912f, kTurn = 0.01f;
    if (At<int32_t>(ball_ + kBallState) != kSetPiece_INF || !(At<uint8_t>(analysis_ + kSetPieceA) || At<uint8_t>(analysis_ + kSetPieceB))) return false;
    const uint64_t he = At<uint64_t>(AddressOf(LastTouched()));
    const int32_t player = Call<int32_t>(s_, pes_fn_140A62E40, Call<uint64_t>(s_, pes_fn_140A489D0, Main(), int32_t(he)), he);
    const uint64_t motion = Call<uint64_t>(s_, pes_fn_140A48A10, Main(), player);
    pes::restart::Spot turn;
    return std::abs(At<float>(Call<uint64_t>(s_, pes_fn_140A6C6D0, motion, AddressOf(turn), kLooksAhead_s / FramesPerSecond(s_)))) > kTurn;
  }

  const Identity& LastTouched() const { return At<Identity>(events_ + kEventsLastTouched); }
  uint64_t Team(int side) { return Call<uint64_t>(s_, pes_fn_140A48A30, Main(), side); }
  static int SideOf(uint32_t player) { return player >= kTeamSize && player < kPlayers; }

  Touch ReadTouch(int which) {
    constexpr uint64_t kWho = 0x04, kFrame = 0x10, kUnknown_1C = 0x1C;
    const uint64_t event = Call<uint64_t>(s_, pes_fn_140A3E190, events_, which);
    const Identity who = At<Identity>(event + kWho);
    const bool is_a_man = Call<bool>(s_, pes_fn_140A60530, AddressOf(who));
    return {.kind = At<int32_t>(event),
            .player = is_a_man ? Call<int32_t>(s_, pes_fn_140A62EE0, teams_, who.side, who.number) : kNobody,
            .side = who.side,
            .frames_ago = At<uint32_t>(match_ + kMatchFrame) - At<uint32_t>(event + kFrame),
            .unknown_1C = At<int32_t>(event + kUnknown_1C) == 1};
  }

  Moment Look() {
    using pes::restart::Spot;
    constexpr uint64_t kHalfLength = 0x00, kBoxLine = 0x18, kBoxHalfWidth = 0x1C, kFirstAtBall[] = {0x24844, 0x2489C};
    constexpr float kBallIsForeseen_frames = 250;
    const uint64_t field = At<uint64_t>(Main() + kMainField);
    const StoppageRecord& next = At<StoppageRecord>(At<uint64_t>(judge_ + kJudgeNext));
    const uint32_t holder = Call<uint32_t>(s_, pes_fn_140A627E0, teams_, 0);
    const uint64_t team = Team(holder < kPlayers ? SideOf(holder) : LastTouched().side);
    const float home = At<float>(analysis_ + kFirstAtBall[0]), away = At<float>(analysis_ + kFirstAtBall[1]), first = away <= home ? away : home;
    const Spot& moves = At<Spot>(ball_ + kBallMoves);
    return {.frames_per_second = WholeFramesPerSecond(s_),
            .half_length = At<float>(field + kHalfLength),
            .box_line = At<float>(field + kBoxLine),
            .box_half_width = At<float>(field + kBoxHalfWidth),
            .ball = At<Spot>(ball_ + kBallNow),
            .ball_before = At<Spot>(ball_ + kBallBefore),
            .ball_moves_x = moves.x,
            .ball_moves_z = moves.z,
            .forward = At<int8_t>(team + kTeamForward),
            .side_has_ball = At<uint8_t>(team + kTeamHasBall) != 0,
            .unknown_11A0 = uint32_t(ClockOf(match_).frames.unknown_08),
            .last = ReadTouch(0),
            .before_last = ReadTouch(1),
            .frames_since_kick = Call<uint32_t>(s_, pes_fn_140A3E840, events_, 0),
            .first_at_ball = {home, away},
            .ball_then = first < kBallIsForeseen_frames ? At<Spot>(Call<uint64_t>(s_, pes_fn_140A6CF70, ball_, int32_t(int64_t(first)))) : Spot{},
            .holder_forward = holder < kPlayers ? At<int8_t>(team + kTeamForward) : 0,
            .next = next.restart,
            .next_reason = next.reason,
            .next_forward = next.restart == Restart::kThrowIn ? float(At<int8_t>(Team(next.side) + kTeamForward)) : 0,
            .next_spot_x = next.spot.x};
  }

  PesState& s_;
  uint64_t judge_, match_, teams_, events_, analysis_, ball_;
};

void EndTheHalf(PesState& s) {
  const bool ends = LookForTheEnd(s, s.gpr[RCX]).Answer();
  s.gpr[0] = (s.gpr[0] & ~uint64_t{0xFF}) | ends;
}

// --- What follows a half

int GoalsOf(PesState& s, uint64_t controller, int side, int when) {
  constexpr uint64_t kStatistics = 0x750D0, kOfEachSide = 0x59650;
  return Call<uint8_t>(s, pes_fn_1408C9DF0, At<uint64_t>(TeamsOf(controller) + kTeamsBallEvents) + kStatistics + uint64_t(side) * kOfEachSide, when);
}

KnockOutRules ReadRules(uint64_t rules) {
  return {.has_extra_time = At<uint8_t>(rules + 0x66) != 0, .has_shoot_out = At<uint8_t>(rules + 0x67) != 0, .away_goals_count = At<uint8_t>(rules + 0x68) != 0,
          .away_goals_count_in_extra_time = At<uint8_t>(rules + 0x69) != 0};
}

Period AfterTheHalf(PesState& s, uint64_t controller, Period half) {
  constexpr int kInExtraFirstHalf = 2, kInExtraSecondHalf = 3, kInAll = 5;
  constexpr uint64_t kFirstMatchAway = 0x6A, kFirstMatchHome = 0x6B, kExtraSubstitutions = 0x65;
  const uint64_t rules = Rules();
  switch (half) {
    case Period::kFirstHalf: return Period::kHalfTime;
    case Period::kExtraFirstHalf: return Period::kExtraHalfTime;
    case Period::kSecondHalf: {
      const Goals now = {GoalsOf(s, controller, 0, kInAll), GoalsOf(s, controller, 1, kInAll)};
      const Goals first_match = {At<uint8_t>(rules + kFirstMatchHome), At<uint8_t>(rules + kFirstMatchAway)};
      const Period next = AfterSecondHalf(now, first_match, ReadRules(rules));
      if (next == Period::kBreakBeforeExtraTime) Call(s, pes_fn_140443E30, controller, At<uint8_t>(rules + kExtraSubstitutions));
      return next;
    }
    case Period::kExtraSecondHalf: {
      const auto in_extra_time = [&](int side) { return GoalsOf(s, controller, side, kInExtraFirstHalf) + GoalsOf(s, controller, side, kInExtraSecondHalf); };
      return AfterExtraTime({in_extra_time(0), in_extra_time(1)}, ReadRules(rules));
    }
    default: return half;
  }
}

void BlowForTheBreak(PesState& s, uint64_t controller, uint64_t messenger) {
  constexpr uint32_t kMessage_56 = 0x1050056, kMessage_5B = 0x105005B;
  constexpr uint64_t kUnknown_17850 = 0x17850;
  Tell(s, messenger, kMessage_56);
  At<uint8_t>(controller + kUnknown_17850) = 1;
  Clock& clock = OwnClock(controller);
  clock.period = AfterTheHalf(s, controller, ClockOf(MatchRecord()).period);
  Call(s, pes_fn_140A3CBC0, controller + kClock, 0.0f);
  clock.stopped = clock.added = 0;
  At<float>(controller + kPeriodBeganAt) = 0;
  Call(s, pes_fn_1404455F0, controller, messenger);
  Tell(s, messenger, kMessage_5B);
}

// --- While the ball is in play

// What the judge says of an advantage in this frame.
struct Advantage {
  uint8_t begins, unknown_01[3];
  KeptCard card;
  uint8_t ends;
};
static_assert(offsetof(Advantage, card) == 0x04 && offsetof(Advantage, ends) == 0x1C);

void KeepCard(PesState& s, uint64_t record, bool has_card, const KeptCard& card) {
  At<uint8_t>(record + kMatchHasKeptCard) = has_card;
  At<KeptCard>(record + kMatchKeptCard) = card;
  At<float>(record + kMatchCardKeptSince) = Call<float>(s, pes_fn_140A3C070, record + kMatchClock) + ClockOf(record).stopped;
}

// The referee's arms go out, or down again; the foul keeps its card and its replay for the next stoppage.
void ShowAdvantage(PesState& s, uint64_t controller, uint64_t messenger, Advantage& advantage) {
  constexpr KeptCard kNoCard = {.fouler = kNobody, .victim = kNobody, .foulers_pad = kNoPad, .victims_pad = kNoPad, .card = 0, .frame = 0};
  constexpr uint64_t kAdvantageIsOver = 0x56CD, kSign = 0x16B8;
  constexpr float kSignComes_s = 2;  // after the foul
  const WritableRecord record(s, controller);
  if (advantage.begins) {
    At<uint8_t>(controller + kAdvantageSignalled) = 1;
    KeepCard(s, record.at, true, advantage.card);
    const int32_t minute = Call<int32_t>(s, pes_fn_140A3C180, record.at);
    const uint32_t seconds = uint32_t(int64_t(TimeOf(s, record.at + kMatchClock))) / uint32_t(kUnitsPerSecond);
    const int32_t comes_in = advantage.card.frame + int32_t(float(WholeFramesPerSecond(s)) * kSignComes_s) - At<int32_t>(record.at + kMatchFrame);
    if (comes_in >= 0) {
      TellOfAdvantage(s, messenger);
      const bool is_shown = Call<bool>(s, pes_fn_140A688C0, record.at + kSign, minute, seconds % uint32_t(kSecondsPerMinute), int8_t(ClockOf(record.at).period));
      if (is_shown) At<int32_t>(record.at + kSign) = comes_in;
    }
    advantage.begins = 0;
    advantage.card = kNoCard;
  }
  if (advantage.ends) {
    At<uint8_t>(controller + kAdvantageSignalled) = 0;
    TellOfAdvantage(s, messenger);
    KeepCard(s, record.at, false, kNoCard);
    advantage.ends = 0;
    At<uint8_t>(controller + kAdvantageIsOver) = 1;
  }
}

void AskTheJudge(PesState& s, uint64_t controller) {
  struct {
    uint64_t teams, unknown_08;
    int32_t nobody = kNobody;
  } const context = {.teams = TeamsOf(controller), .unknown_08 = At<uint64_t>(At<uint64_t>(controller + kTeams) + 8)};
  const uint64_t judge = controller + kJudge;
  Call(s, pes_fn_14050B2B0, judge, controller + kNextStoppage, AddressOf(context));
  Call(s, pes_fn_14050C3E0, judge);
  Call(s, pes_fn_14050C3C0, judge);
}

// (controller, messenger): the step that lasts from a kick to the next whistle
void PlayOn(PesState& s) {
  constexpr uint64_t kScreen_IsDrawn = 0xB9A0, kScreen_MayBeDrawn = 0xB9A1, kPads = 0x17C30, kNote = 0xCF8, kMoments = 0x1E8, kAdvantage = kJudge + 0xA8;
  constexpr uint32_t kMessage_47 = 0x1050047, kEvery_frames = 10;
  const uint64_t controller = s.gpr[RCX], messenger = s.gpr[RDX], match = MatchRecord();
  if (At<uint8_t>(match + kMatchKind)) return;
  const uint64_t screen = Call<uint64_t>(s, pes_fn_141B985E0);  // INF
  if (!At<uint8_t>(screen + kScreen_IsDrawn)) At<uint8_t>(screen + kScreen_MayBeDrawn) = 1;
  if (At<uint32_t>(match + kMatchFrame) % kEvery_frames == 0) Tell(s, messenger, kMessage_47);
  Call(s, pes_fn_140444570, controller, messenger, false, Call<uint64_t>(s, pes_fn_14042A7B0, controller + kPads));
  Call(s, pes_fn_140429450, controller + kPads);
  AskTheJudge(s, controller);
  Call(s, pes_fn_140481FF0, controller + kNote);
  ShowAdvantage(s, controller, messenger, At<Advantage>(controller + kAdvantage));
  const StoppageRecord& next = NextStoppage(controller);
  if (next.restart == Restart::kNone) {
    Call(s, pes_fn_140444A20, controller, messenger);
    Call(s, pes_fn_140445210, controller, messenger);
    Call(s, pes_fn_140479880, controller + kMoments, TeamsOf(controller));
    return;
  }
  if (next.restart == Restart::kPeriodEnd) BlowForTheBreak(s, controller, messenger);
  Call(s, pes_fn_1404537B0, controller);
}

// (controller): the break goes on until the picture is black, then comes the kick-off
void WaitForTheBreakToEnd(PesState& s) {
  constexpr int kGameLayer = 1, kMenuLayer = 0, kFadesOut = 1, kIsBlack = 2;
  const uint64_t controller = s.gpr[RCX];
  const StoppageRecord& now = StoppageOf(MatchRecord());
  if (now.restart != Restart::kPeriodEnd) return;
  const auto curtain = [&] { return Call<uint64_t>(s, pes_fn_141F159F0); };
  const auto is = [&](int layer, int state) { return Call<int32_t>(s, pes_fn_141F15A00, curtain(), layer) == state; };
  if (!IsOnline(s) && is(kGameLayer, kFadesOut)) return;
  if (is(kGameLayer, kIsBlack) && is(kMenuLayer, kIsBlack)) Call(s, pes_fn_141F15F00, curtain(), 0.0f, 0, 0);
  StoppageRecord& next = NextStoppage(controller);
  next.restart = Restart::kKickOff;
  next.side = now.side;
  next.spot = next.spot_again = now.spot;
  next.reason = Reason::kMatchBegins;
  Call(s, pes_fn_1404537B0, controller);
}

}  // namespace

PES_REPLACE_ANSWERS(14050B9B0, EndTheHalf, 1, {s.gpr[RCX], 0x3C8})
PES_REPLACE_ORDERS(14044CE80, RunClock, {s.gpr[RCX], kControllerBytes}, {0x1436F09D8, 4})
PES_REPLACE_ORDERS(1404494E0, PlayOn, {s.gpr[RCX], kControllerBytes})
PES_REPLACE_ORDERS(1404491D0, WaitForTheBreakToEnd, {s.gpr[RCX], kControllerBytes})
