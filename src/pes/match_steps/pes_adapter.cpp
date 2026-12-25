// Where PES writes and runs the list of steps. Everything here knows PES's calling convention and addresses; nothing else in this directory does.
// What is known of them: docs/re/pes-re-A5Judge.md 3, docs/re/pes-re-foul-choreography.md 4.
#include <cstring>

#include "../match_controller.hpp"
#include "../pes_replace.hpp"
#include "stoppages.hpp"

// PES's functions these call.
#define PES_FUNCTIONS(X)                                                                                                                    \
  X(1404447C0) X(140444D20) X(140444F00) X(140445750) X(140446350) X(140446390) X(140447B50) X(1404485F0) X(140448760) X(1404488E0)     \
  X(140448E50) X(140449130) X(1404491D0) X(1404492D0) X(140449390) X(1404494E0) X(140449B00) X(140449D20) X(14044A180) X(14044A2A0)     \
  X(14044A3E0) X(14044AF70) X(14044B1D0) X(14044B380) X(14044B860) X(14044B8A0) X(14044BB40) X(14044BFB0) X(14044C6E0) X(14044C7B0)     \
  X(14044D110) X(14044D2E0) X(14044DDA0) X(140450F10) X(1404511E0) X(140451480) X(1404459F0) X(140452F30) X(140455970)     \
  X(14047D5D0) X(14047FE90) X(140482010) X(140482210) X(1404849E0) X(140488450) X(14048D610) X(14048F780) X(1404A7130) X(1404A9CE0)     \
  X(140A3C050) X(140A48A30) X(140A59AF0) X(140A60610) X(141E532D0) X(141F159F0) X(141F15FC0) X(141F5E3E0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::match_steps;
using namespace pes::controller;
using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8, R9 = 9 };
constexpr int kNothing = 0;

// What PES says to the rest of the program on the way. What these mean is known only where they have a name.
constexpr uint32_t kHoldTheMatch = 0x1050004, kEndOfPeriod_INF = 0x105001B, kMessage_47 = 0x1050047, kAfterThePlan = 0x1050048, kMatchEnds_54 = 0x1050054,
                   kMatchEnds_4D = 0x105004D;

// The controller, besides what match_controller.hpp has.
constexpr uint64_t kFilm = 0x1D8, kReplays_INF = 0x6D8, kSubstitutionScene = 0x740, kScene_770 = 0x770, kScene_7D0 = 0x7D0, kScene_838 = 0x838;
constexpr uint64_t kHoldsPlayers = 0x2950, kUnknown_29A0 = 0x29A0, kUnknown_2974 = 0x2974, kUnknown_2982 = 0x2982, kUnknown_293D = 0x293D;
constexpr uint64_t kRunningStep = 0x2B68, kTakersChosenByUser_INF = 0x2806, kPlaceAgain_27D9 = 0x27D9, kPlaceAgain_27DA = 0x27DA;
constexpr uint64_t kQuickThrower = 0x27F4, kQuickRestart = 0x27FC, kQuickFrom = 0x2800, kUnknown_27EC = 0x27EC, kUnknown_27ED = 0x27ED, kUnknown_2808 = 0x2808;
constexpr uint64_t kWall = 0x2AB4, kFreeKickIsQuick_INF = 0x49F4, kNoQuickRestart_INF = 0x4A11, kJudgesNote = 0xCF8;
constexpr uint64_t kUnknown_5810 = 0x5810, kUnknown_57FC = 0x57FC, kUnknown_5730 = 0x5730, kUnknown_5734 = 0x5734, kUnknown_58D0 = 0x58D0;
constexpr uint64_t kUnknown_17850 = 0x17850, kStopNote = 0x17868, kDrillHolder = 0x17FA8;

// --- The list

void ClearSteps(PesState& s, uint64_t controller, Programme programme) {
  Steps& steps = StepsOf(controller);
  steps.programme = programme;
  for (Step& step : steps.list.step) step = Step::kNone;
  steps.list.at = steps.list.count = steps.list.phase = steps.list.countdown = 0;
  steps.hold_s = 0, steps.waited = steps.unknown_8FC = steps.frames = 0;
  std::memset(steps.unknown_86C, 0, sizeof steps.unknown_86C);
  steps.extra_frames = 0;
  steps.has_stop_note = 1;
  Call(s, pes_fn_14047D5D0, controller);
  Call(s, pes_fn_14047FE90, controller + kReplays_INF);
  Call(s, pes_fn_1404849E0, controller + kSubstitutionScene);
  Call(s, pes_fn_140488450, controller + kScene_770);
  At<int32_t>(controller + kScene_7D0) = At<int32_t>(controller + kScene_838) = At<int32_t>(controller + kFilm) = 0;
  steps.unknown_870 = 0;
  At<int32_t>(controller + kUnknown_5734) = 0;
  At<uint8_t>(controller + kUnknown_5730) = 0;
  At<uint16_t>(controller + kUnknown_5730 + 2) = 0;
  At<uint8_t>(controller + kUnknown_293D) = At<uint8_t>(controller + kUnknown_2982) = At<uint8_t>(controller + kHoldsPlayers) = 0;
  constexpr int32_t kUnset[] = {8, 8, 9};
  std::memcpy(&At<int32_t>(controller + kUnknown_2974), kUnset, sizeof kUnset);
  At<int32_t>(controller + kUnknown_29A0) = 3;
  At<uint64_t>(controller + kUnknown_57FC) = 0;
  At<uint8_t>(controller + kUnknown_5810) = At<uint8_t>(controller + kUnknown_17850) = 0;
}

void HoldPlayers(uint64_t controller) { At<uint8_t>(controller + kPlayersMayMove_INF) = 0; }
void LetPlayersMove(uint64_t controller) { At<uint8_t>(controller + kPlayersMayMove_INF) = 1; }

// What the scenes and the replay want to know of the stoppage.
enum class NoteKind : int32_t { kGoal = 0, kFoul = 1, kOffside = 2, kPeriodEnd = 4, kBallOut = 5 };
void StartStopNote(PesState& s, uint64_t controller, NoteKind kind) {
  constexpr uint64_t kKind = 0x88;
  const uint64_t note = Call<uint64_t>(s, pes_fn_1404511E0, controller + kStopNote);
  Call(s, pes_fn_140A60610, note);
  At<NoteKind>(note + kKind) = kind;
  Call(s, pes_fn_140445750, controller + kStopNote);
  if (IsTraining(s)) HoldPlayers(controller);
}

// --- What the lists depend on

constexpr uint8_t kClipOfDuel_8 = 8, kClipOfDuel_9 = 9;  // INF

Shown::Substitution WaitingSubstitution(PesState& s, uint64_t controller) {
  return Shown::Substitution(Call<int32_t>(s, pes_fn_140482210, controller + kSubstitutionScene, TeamsOf(controller), controller, true));
}

int ManWhoIsDown(PesState& s) {
  constexpr int kKnock = 1;
  return FirstOnThePitch(s, [](const Man& man) { return man.injury == kKnock; });
}

Shown WhatToShow(PesState& s, uint64_t controller, bool card_is_due) {
  const uint64_t match = MatchRecord();
  const uint8_t clip = At<uint8_t>(match + kMatchClips);
  return {.is_fast_forward = At<uint8_t>(match + kMatchFastForward) != 0,
          .has_replay = clip != kNoClip,
          .has_scene_0x0A = clip == kClipOfDuel_8 || clip == kClipOfDuel_9,
          .man_is_hurt = HurtMan(s) != kNobody,
          .man_is_down = ManWhoIsDown(s) != kNobody,
          .card_is_due = card_is_due,
          .advantage_was_signalled = At<uint8_t>(controller + kAdvantageSignalled) != 0,
          .substitution = WaitingSubstitution(s, controller)};
}

// The card that was kept back while the advantage was played, if it is not too late for it. Then the signal goes off too.
bool CardIsDue(PesState& s, uint64_t controller, uint64_t messenger) {
  constexpr uint64_t kDue = 0x56CF, kForgotten = 0x56CE;
  constexpr uint32_t kTooLate_min = 16;
  constexpr float kMinute = 3600;
  const uint64_t match = MatchRecord();
  if (!At<uint8_t>(match + kMatchHasKeptCard)) return false;
  const uint8_t clip = At<uint8_t>(match + kMatchClips);
  const bool clip_allows_it = (clip >= 7 && clip <= 9) || clip == 15 || clip == kNoClip;
  const Stoppage stoppage = Told(StoppageOf(match));
  const bool stop_allows_it = stoppage.reason == Reason::kBallOut || (stoppage.reason == Reason::kFoul && stoppage.is_offside);
  const float since = Call<float>(s, pes_fn_140A3C050, match + kMatchClock) - At<float>(match + kMatchCardKeptSince);
  if (uint32_t(int64_t(since)) / uint32_t(kMinute) < kTooLate_min && clip_allows_it && stop_allows_it) {
    At<uint8_t>(controller + kDue) = 1;
    return true;
  }
  At<uint8_t>(controller + kAdvantageSignalled) = 0;
  {
    const WritableRecord record(s, controller);
    At<uint8_t>(record.at + kMatchHasKeptCard) = 0;
    At<KeptCard>(record.at + kMatchKeptCard).fouler = At<KeptCard>(record.at + kMatchKeptCard).victim = kNobody;
  }
  At<uint8_t>(controller + kForgotten) = 1;
  TellOfAdvantage(s, messenger);
  return false;
}

// --- The lists

// From the new picture on: everybody to his place, and the coaches may look at their men.
void AddRestart(PesState& s, uint64_t controller, uint64_t messenger, Step fade_in) {
  StepList& steps = StepsOf(controller).list;
  HoldPlayers(controller);
  AddPlacement(steps, StoppageOf(MatchRecord()).restart);
  if (IsDrill(s)) return steps.Add(Step::kDrill_0x3C);
  Call(s, pes_fn_1404447C0, controller);  // INF: who left the pitch in this period, for the caption
  AddAwaitKick(steps, fade_in);
  Call(s, pes_fn_140452F30, controller, messenger, false, false);  // which coach may change something now
}

void PlanAfterFadeOut(PesState& s, uint64_t controller, uint64_t messenger, Programme programme) {
  ClearSteps(s, controller, programme);
  StepsOf(controller).list.Add({Step::kFadeOut, Step::kReleaseMatch});
  AddRestart(s, controller, messenger, Step::kFadeInAtKickOff);
}

void PlanGoal(PesState& s, uint64_t controller) {
  constexpr uint64_t kNextGoalWins = 0x84;
  const Stoppage stoppage = Told(StoppageOf(MatchRecord()));
  ClearSteps(s, controller, Programme::kGoal);
  HoldPlayers(controller);
  StartStopNote(s, controller, NoteKind::kGoal);
  AddGoal(StepsOf(controller).list, stoppage,
          {.is_fast_forward = At<uint8_t>(MatchRecord() + kMatchFastForward) != 0, .decides_the_match = At<uint8_t>(Rules() + kNextGoalWins) != 0, .is_online = IsOnline(s)});
}

// The ball is near the line and a man near the ball: he throws it in without the whole ceremony.
bool MayThrowInAtOnce(PesState& s, uint64_t controller) {
  constexpr uint64_t kWaitingChanges = 0x90;
  for (const int side : {0, 1})
    if (At<int32_t>(Call<uint64_t>(s, pes_fn_140A48A30, Main(), side) + kWaitingChanges)) return false;
  if (Call<bool>(s, pes_fn_140450F10)) return false;  // INF: somebody is not ready
  const bool has_thrower = Call<bool>(s, pes_fn_140444F00, controller);
  return has_thrower && HurtMan(s) == kNobody && ManWhoIsDown(s) == kNobody;
}

void PlanBallOut(PesState& s, uint64_t controller, uint64_t messenger, Restart restart) {
  const auto add = restart == Restart::kThrowIn ? AddThrowIn : restart == Restart::kGoalKick ? AddGoalKick : AddCorner;
  ClearSteps(s, controller, ProgrammeOf(restart));
  if (restart == Restart::kThrowIn && MayThrowInAtOnce(s, controller)) return StepsOf(controller).list.Add(Step::kQuickThrowIn);
  const bool card_is_due = CardIsDue(s, controller, messenger);
  StartStopNote(s, controller, NoteKind::kBallOut);
  const Step fade_in = add(StepsOf(controller).list, Told(StoppageOf(MatchRecord())), WhatToShow(s, controller, card_is_due));
  AddRestart(s, controller, messenger, fade_in);
  if (restart == Restart::kThrowIn) At<int32_t>(controller + kQuickRestart) = 0;
}

void PlanFoul(PesState& s, uint64_t controller, uint64_t messenger) {
  const uint64_t match = MatchRecord();
  const Stoppage stoppage = Told(StoppageOf(match));
  StepList& steps = StepsOf(controller).list;
  ClearSteps(s, controller, Programme::kFoul);
  Step fade_in = Step::kFadeInAfterBallOut;
  if (stoppage.reason == Reason::kCalledOff || At<uint8_t>(match + kMatchKind)) {
    steps.Add({Step::kCut, Step::kReleaseMatch});
  } else if (stoppage.is_offside) {
    const bool card_is_due = CardIsDue(s, controller, messenger);
    StartStopNote(s, controller, card_is_due ? NoteKind::kFoul : NoteKind::kOffside);
    fade_in = AddOffside(steps, stoppage, WhatToShow(s, controller, card_is_due));
  } else if (Call<bool>(s, pes_fn_140444D20, controller)) {  // the fouled side may go on at once
    constexpr uint64_t kPauseOnline = 0xD8;
    At<int32_t>(controller + kQuickFrom) = At<int32_t>(match + kMatchFrame);
    steps.Add(Step::kAwaitQuickFreeKick);
    return CallOf(s, Online(), kPauseOnline, 0);
  } else {
    StartStopNote(s, controller, NoteKind::kFoul);
    fade_in = AddFoul(steps, stoppage, WhatToShow(s, controller, false));
    At<int32_t>(controller + kQuickRestart) = 0;
    if (stoppage.reason == Reason::kForfeit) return;  // the match ends when the takers are chosen
  }
  AddRestart(s, controller, messenger, fade_in);
  At<int32_t>(controller + kQuickRestart) = 0;
}

void PlanPeriodEnd(PesState& s, uint64_t controller, uint64_t messenger) {
  constexpr uint64_t kPeriodIsOver = 0xE8, kMatchIsOver = 0x178;
  ClearSteps(s, controller, Programme::kPeriodEnd);
  HoldPlayers(controller);
  CallOf(s, Online(), kPeriodIsOver);
  Tell(s, messenger, kMatchEnds_54);
  StepsOf(controller).has_stop_note = 0;
  const Period period = ClockOf(MatchRecord()).period;
  if (period == Period::kOver) {
    Tell(s, messenger, kMatchEnds_4D);
    CallOf(s, Online(), kMatchIsOver);
  }
  StartStopNote(s, controller, NoteKind::kPeriodEnd);
  AddPeriodEnd(StepsOf(controller).list, Told(StoppageOf(MatchRecord())), period == Period::kOver, period == Period::kBreakBeforeShootOut);
}

void PlanTraining(PesState& s, uint64_t controller, Restart restart) {
  HoldPlayers(controller);
  ClearSteps(s, controller, ProgrammeOf(restart));
  StepList& steps = StepsOf(controller).list;
  steps.Add({Step::kFadeOut, Step::kReleaseMatch});
  AddShortPlacement(steps, restart);
}

void PlanDrill(PesState& s, uint64_t controller) {
  constexpr uint64_t kPrepare = 0x08;
  ClearSteps(s, controller, Programme::kDrill);
  const uint64_t drill = Call<uint64_t>(s, pes_fn_140455970, controller);
  Call(s, pes_fn_14048D610, drill);
  CallOf(s, drill, kPrepare);
  HoldPlayers(controller);
  StepsOf(controller).list.Add({Step::kFadeOut, Step::kReleaseMatch, Step::kDrill_0x3D, Step::kDrill_0x3E, Step::kDrill_0x3F, Step::kCarryOutSubstitutions,
                                Step::kListWhoPlays, Step::kPlacePlayers, Step::kSettlePlayers, Step::kFadeInAtKickOff, Step::kShowCaption, Step::kAwaitKick});
}

// The kinds of match that restart in their own way. Returns whether this is one.
bool PlanOtherMatch(PesState& s, uint64_t controller) {
  constexpr uint8_t kKind9 = 9, kKind10 = 10, kKind16 = 16;
  const uint8_t kind = At<uint8_t>(MatchRecord() + kMatchKind);
  if (kind < kKind9 || kind > kKind16) return false;
  if (kind <= kKind10) {
    ClearSteps(s, controller, Programme::kOtherMatch);
    StepsOf(controller).list.Add({Step::kReleaseMatch, Step::kOfferGamePlan, Step::kListWhoPlays, Step::kChooseTakers, Step::kPlacePlayers, Step::kSettlePlayers,
                                  Step::kShowCaption, Step::kAwaitKick});
    return true;
  }
  ClearSteps(s, controller, Programme::kOtherMatch);
  StepsOf(controller).list.Add({Step::kFadeOut, Step::kReleaseMatch, Step::kNothing_0x32, Step::kFadeOut});
  AddRestart(s, controller, kNothing, Step::kFadeInAtKickOff);
  if (kind == kKind16) OwnClock(controller).play = Play::kStopped;
  return true;
}

void Plan(PesState& s, uint64_t controller, uint64_t messenger) {
  if (PlanOtherMatch(s, controller)) return;
  const Stoppage stoppage = Told(StoppageOf(MatchRecord()));
  switch (stoppage.reason) {
    case Reason::kMatchBegins: return PlanAfterFadeOut(s, controller, messenger, Programme::kMatchBegins);
    case Reason::kGoal: return PlanGoal(s, controller);
    case Reason::kTraining:
      if (stoppage.restart >= Restart::kKickOff && stoppage.restart <= Restart::kPenalty) PlanTraining(s, controller, stoppage.restart);
      return;
    case Reason::kDrill: return PlanDrill(s, controller);
    default: break;
  }
  if (stoppage.reason == Reason::kFoul && stoppage.is_offside_goal) return PlanGoal(s, controller);
  switch (stoppage.restart) {
    case Restart::kKickOff: return PlanAfterFadeOut(s, controller, messenger, Programme::kKickOff);
    case Restart::kThrowIn:
    case Restart::kGoalKick:
    case Restart::kCorner: return PlanBallOut(s, controller, messenger, stoppage.restart);
    case Restart::kFreeKick:
    case Restart::kPenalty: return PlanFoul(s, controller, messenger);
    case Restart::kPeriodEnd: return PlanPeriodEnd(s, controller, messenger);
    default: return;
  }
}

// --- Into a stoppage and out of it

void StartStoppage(PesState& s, uint64_t controller) {
  const StoppageRecord& next = NextStoppage(controller);
  const bool may_be_quick = next.restart == Restart::kThrowIn || (next.restart == Restart::kFreeKick && next.foul_kind != kOffside);
  if (!next.is_offside_goal && may_be_quick) At<int32_t>(controller + kQuickRestart) = !IsTraining(s);
  Call(s, pes_fn_140482010, controller + kJudgesNote, TeamsOf(controller), int32_t(OwnClock(controller).period), int32_t(next.reason),
       controller + kNextStoppage);
  At<int32_t>(controller + kTakers) = At<int32_t>(controller + kTakers + 4) = kNobody;
  At<uint16_t>(controller + kTakersChosenByUser_INF) = 0;
  ClearSteps(s, controller, Programme::kPlan);
  StepsOf(controller).list.Add(Step::kPlan);
  OwnClock(controller).play = Play::kStopped;
}

// Everybody stood ready, but a side changed its men or its taker.
void PlaceAgain(PesState& s, uint64_t controller) {
  HoldPlayers(controller);
  ClearSteps(s, controller, Programme::kPlan);
  StepList& steps = StepsOf(controller).list;
  if (WaitingSubstitution(s, controller) != Shown::kNobody) steps.Add({Step::kNoteTheStop, Step::kCut, Step::kSubstitutionScene});
  steps.Add(Step::kFadeOut);
  AddShortPlacement(steps, StoppageOf(MatchRecord()).restart);
  OwnClock(controller).play = Play::kStopped;
  NextStoppage(controller).reason = Reason::kPlacedAgain;
  At<uint16_t>(controller + kPlaceAgain_27DA) = 0;
  At<uint8_t>(controller + kPlaceAgain_27D9) = 1;
  At<uint16_t>(controller + kUnknown_27ED) = 0;
  At<int32_t>(controller + kUnknown_2808) = kNobody;
}

void StartTraining(PesState& s, uint64_t controller) {
  At<float>(controller + kPeriodBeganAt) = 0;
  OwnClock(controller).period = Period::kFirstHalf;
  OwnClock(controller).play = Play::kRunning;
  ClearSteps(s, controller, Programme::kTraining);
  StepsOf(controller).list.Add({Step::kTraining_0x39, Step::kTraining_0x3A});
  At<uint8_t>(controller + kUnknown_58D0) = 0;
  Call(s, pes_fn_1404A7130, controller);
}

void StartDrill(PesState& s, uint64_t controller) {
  constexpr uint64_t kBegin = 0x40, kHeldDrill = 0x17FC8;
  const uint64_t clock = controller + kClock, teams = At<uint64_t>(controller + kTeams), drill = Call<uint64_t>(s, pes_fn_140455970, controller);
  CallOf(s, drill, kBegin, clock, teams, At<uint64_t>(controller + kHeldDrill));
  Call(s, pes_fn_14048F780, drill, clock, teams);
  At<float>(controller + kPeriodBeganAt) = 0;
  OwnClock(controller).period = Period::kFirstHalf;
  OwnClock(controller).play = Play::kRunning;
  ClearSteps(s, controller, Programme::kDrill);
  StepsOf(controller).list.Add(Step::kDrill_0x40);
}

// The ball is kicked: play runs again.
void StartPlay(PesState& s, uint64_t controller) {
  Steps& steps = StepsOf(controller);
  At<int32_t>(controller + kQuickRestart) = 0;
  At<int32_t>(controller + kQuickThrower) = kNobody;
  LetPlayersMove(controller);
  At<uint8_t>(controller + kUnknown_5810) = 0;
  if (steps.list.Current() == Step::kShootOut_0x2D) {
    steps.list.phase = 1;
    OwnClock(controller).play = Play::kRunning;
    return;
  }
  At<uint8_t>(controller + kUnknown_27EC) = 0;
  if (IsTraining(s)) return StartTraining(s, controller);
  Call(s, pes_fn_140451480, controller + kDrillHolder);
  const uint64_t drill = At<uint64_t>(controller + kDrillHolder + 0x20);
  if (drill && Call<bool>(s, pes_fn_1423E7FD0, drill)) {
    StartDrill(s, controller);
    return Call(s, pes_fn_1404459F0, controller + kDrillHolder);
  }
  Call(s, pes_fn_1404459F0, controller + kDrillHolder);
  Period period = ClockOf(MatchRecord()).period;
  if (StoppageOf(MatchRecord()).restart == Restart::kKickOff) {
    period = pes::match_periods::AfterTheBreak(period);
    At<float>(controller + kPeriodBeganAt) = Call<float>(s, pes_fn_140A3C050, controller + kClock);
    Call(s, pes_fn_141F5E3E0);  // the films of this period
  }
  if (period == Period::kNone) return;
  OwnClock(controller).period = period;
  OwnClock(controller).play = Play::kRunning;
  ClearSteps(s, controller, Programme::kInPlay);
  steps.list.Add(Step::kInPlay);
}

// The next goal wins, and this was it.
bool DecideByThisGoal(PesState& s, uint64_t controller, uint64_t messenger) {
  constexpr uint64_t kPeriodIsOver = 0xE8, kMatchIsOver = 0x178;
  HoldPlayers(controller);
  CallOf(s, Online(), kPeriodIsOver);
  Tell(s, messenger, kMatchEnds_54);
  OwnClock(controller).period = Period::kOver;
  NextStoppage(controller).restart = Restart::kPeriodEnd;
  NextStoppage(controller).reason = Reason::kPeriodOver;
  Tell(s, messenger, kMatchEnds_4D);
  CallOf(s, Online(), kMatchIsOver);
  StepsOf(controller).list.Add({Step::kCut, Step::kEndTheMatch, Step::kReleaseMatch});
  return true;
}

// --- One step after the other

struct Frame {  // what the controller's caller hands to every step
  uint64_t messenger;
  bool is_skipped;  // INF: somebody wants the scenes to end
  uint64_t unknown;
};

bool ChooseTakers(PesState& s, uint64_t controller, const Frame& frame) {
  constexpr int kBlack = 6;
  const bool is_done = Call<bool>(s, pes_fn_140447B50, controller, frame.messenger);
  if (StoppageOf(MatchRecord()).reason != Reason::kForfeit) return is_done;
  Call(s, pes_fn_141F15FC0, Call<uint64_t>(s, pes_fn_141F159F0), kBlack, 0.0f, 0, 0, 0);  // too few men are left
  PlanPeriodEnd(s, controller, frame.messenger);
  return is_done;
}

bool EndTheMatch(PesState& s, uint64_t controller, const Frame& frame) {
  constexpr uint64_t kBallEvents = 0xE0, kAllIsCounted_INF = 0x1829C5, kEndOnline = 0x18;
  if (!At<uint8_t>(At<uint64_t>(TeamsOf(controller) + kBallEvents) + kAllIsCounted_INF)) return false;
  Tell(s, frame.messenger, kMessage_47);
  if (StoppageOf(MatchRecord()).reason != Reason::kForfeit) CallOf(s, Online(), kEndOnline, 0);
  return true;
}

bool Pause(PesState& s, uint64_t controller) {
  constexpr float kPause_s = 2.5f;
  return float(++StepsOf(controller).frames) > Call<float>(s, pes_fn_141E532D0) * kPause_s;
}

// Carries the step out for this frame and says whether it is done.
bool RunStep(PesState& s, uint64_t controller, Step step, const Frame& frame) {
  const uint64_t messenger = frame.messenger;
  const auto run = [&](void (*handler)(PesState&), auto... arguments) { return Call<bool>(s, handler, controller, arguments...); };
  switch (step) {
    case Step::kAwaitTheJudge:
      Call(s, pes_fn_140449B00, controller);
      return false;
    case Step::kPlan:
      Call(s, pes_fn_14044D110, controller, messenger);
      if (ClockOf(MatchRecord()).period != Period::kBeforeTheMatch) Tell(s, messenger, kAfterThePlan);
      return false;  // the list is a new one
    case Step::kPause: return Pause(s, controller);
    case Step::kNoteTheStop:
    case Step::kGoalScene:
    case Step::kFoulScene:
    case Step::kBookingScene:
    case Step::kPeriodEndScene:
    case Step::kSubstitutionScene:
    case Step::kHurtManScene:
    case Step::kUnknownScene_0x0A:
    case Step::kBallOutScene: return run(pes_fn_140446390, int64_t(step), frame.is_skipped, messenger, frame.unknown);
    case Step::kFadeInAtKickOff:
    case Step::kFadeInAfterBallOut:
    case Step::kFadeInSlowly:
    case Step::kFadeOut:
    case Step::kCut:
    case Step::kWipe: return run(pes_fn_1404488E0, int32_t(step), messenger);
    case Step::kListWhoPlays:
      if (ClockOf(MatchRecord()).period != Period::kShootOut && !run(pes_fn_140448760)) run(pes_fn_1404485F0);
      return true;
    case Step::kChooseTakers: return ChooseTakers(s, controller, frame);
    case Step::kPlacePlayers: return run(pes_fn_14044A2A0, messenger);
    case Step::kSettlePlayers: return run(pes_fn_14044BB40, messenger);
    case Step::kCarryOutSubstitutions: return run(pes_fn_140449D20, messenger);
    case Step::kPlaceWall: run(pes_fn_1404A9CE0, controller + kWall, MatchRecord() + kMatchStoppage); return true;
    case Step::kAwaitQuickFreeKick: return run(pes_fn_14044DDA0, messenger);
    case Step::kShowCaption: return run(pes_fn_14044BFB0, messenger);
    case Step::kAwaitKick: run(pes_fn_14044D2E0, messenger); return false;
    case Step::kBreak: run(pes_fn_1404491D0); return false;
    case Step::kInPlay: run(pes_fn_1404494E0, messenger); return false;
    case Step::kReplay: return run(pes_fn_14044B1D0, messenger);
    case Step::kReplayOfSecondClip:
    case Step::kReplayOfThirdClip: return run(pes_fn_14044B380, messenger);
    case Step::kReplayOfAdvantageFoul: return run(pes_fn_14044AF70, messenger);
    case Step::kMessage_0x21: return run(pes_fn_14044B860, messenger);
    case Step::kMessage_0x22: return run(pes_fn_140449390, messenger);
    case Step::kOfferGamePlan: return run(pes_fn_140448E50, messenger);
    case Step::kReleaseStopNote: return run(pes_fn_1404492D0);
    case Step::kEndThePeriod:
      Tell(s, messenger, kHoldTheMatch);
      Tell(s, messenger, kEndOfPeriod_INF);
      return true;
    case Step::kEndTheMatch: return EndTheMatch(s, controller, frame);
    case Step::kShootOut_0x29:
    case Step::kShootOut_0x2A:
    case Step::kShootOut_0x2B:
    case Step::kShootOut_0x2C:
    case Step::kShootOut_0x2D:
    case Step::kShootOut_0x2E:
    case Step::kShootOut_0x2F:
    case Step::kShootOut_0x30:
    case Step::kShootOut_0x31: return run(pes_fn_14044A180, int32_t(step), frame.is_skipped, messenger, frame.unknown);
    case Step::kQuickThrowIn: return run(pes_fn_14044B8A0, messenger);
    case Step::kAwaitCoaches: return run(pes_fn_14044A3E0, messenger);
    case Step::kTraining_0x35:
    case Step::kTraining_0x36:
    case Step::kTraining_0x37:
    case Step::kTraining_0x38:
    case Step::kTraining_0x39:
    case Step::kTraining_0x3A: return run(pes_fn_140449130, int32_t(step), messenger);
    case Step::kDrill_0x3B:
    case Step::kDrill_0x3C:
    case Step::kDrill_0x3D:
    case Step::kDrill_0x3E:
    case Step::kDrill_0x3F:
    case Step::kDrill_0x40:
    case Step::kDrill_0x41:
    case Step::kDrill_0x42: return run(pes_fn_14044C7B0, int32_t(step), messenger);
    case Step::kDecideByThisGoal: return DecideByThisGoal(s, controller, messenger);
    case Step::kStartPeriodEnd:
      ClearSteps(s, controller, Programme::kPeriodEnd);
      StepsOf(controller).has_stop_note = 0;
      return true;
    case Step::kReleaseMatch: return run(pes_fn_140446350);
    case Step::kStatisticsReplay: return run(pes_fn_14044C6E0, messenger);
    case Step::kNothing_0x27:
    case Step::kNothing_0x28:
    case Step::kNothing_0x32:
    case Step::kNothing_0x47: return true;
    case Step::kNone: break;
  }
  return false;
}

// Goes through the list until a step needs another frame.
void RunSteps(PesState& s, uint64_t controller, const Frame& frame) {
  Steps& steps = StepsOf(controller);
  for (;;) {
    const Step step = steps.list.Current();
    At<Step>(controller + kRunningStep) = step;
    if (!RunStep(s, controller, step, frame)) return;
    ++steps.list.at;
    steps.frames = steps.waited = 0;
    steps.list.phase = steps.extra_frames = 0;
  }
}

// --- PES's calls

// (controller, programme)
void ClearStepsForPes(PesState& s) { ClearSteps(s, s.gpr[RCX], Programme(int32_t(s.gpr[RDX]))); }
// (controller, kind of note, a card is due, fade in first)
void StartWithScene(PesState& s) {
  const uint64_t controller = s.gpr[RCX];
  const bool card_is_due = uint8_t(s.gpr[R8]) != 0, fades_in_first = uint8_t(s.gpr[R9]) != 0;
  StartStopNote(s, controller, NoteKind(int32_t(s.gpr[RDX])));
  AddScene(StepsOf(controller).list, Told(StoppageOf(MatchRecord())), card_is_due, fades_in_first);
}
// (controller, messenger, how the picture fades in)
void AddRestartForPes(PesState& s) { AddRestart(s, s.gpr[RCX], s.gpr[RDX], Step(int32_t(s.gpr[R8]))); }
// (controller, messenger)
template <void (*plan)(PesState&, uint64_t, uint64_t)>
void PlanForPes(PesState& s) { plan(s, s.gpr[RCX], s.gpr[RDX]); }
// (controller)
template <void (*order)(PesState&, uint64_t)>
void OrderForPes(PesState& s) { order(s, s.gpr[RCX]); }
// (controller, messenger, the scenes are skipped, unknown)
void RunStepsForPes(PesState& s) { RunSteps(s, s.gpr[RCX], {.messenger = s.gpr[RDX], .is_skipped = uint8_t(s.gpr[R8]) != 0, .unknown = s.gpr[R9]}); }

}  // namespace

#define THE_CONTROLLER {s.gpr[RCX], kControllerBytes}
PES_REPLACE_ORDERS(14044C880, RunStepsForPes, THE_CONTROLLER)
PES_REPLACE_ORDERS(140451FD0, ClearStepsForPes, THE_CONTROLLER)
PES_REPLACE_ORDERS(140452260, StartWithScene, THE_CONTROLLER)
PES_REPLACE_ORDERS(1404524E0, AddRestartForPes, THE_CONTROLLER)
PES_REPLACE_ORDERS(1404526A0, PlanForPes<Plan>, THE_CONTROLLER)
PES_REPLACE_ORDERS(1404505D0, PlanForPes<PlanPeriodEnd>, THE_CONTROLLER)
PES_REPLACE_ORDERS(1404537B0, OrderForPes<StartStoppage>, THE_CONTROLLER)
PES_REPLACE_ORDERS(140453890, OrderForPes<PlaceAgain>, THE_CONTROLLER)
PES_REPLACE_ORDERS(140453530, OrderForPes<StartPlay>, THE_CONTROLLER)
