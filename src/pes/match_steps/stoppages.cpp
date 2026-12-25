#include "stoppages.hpp"

namespace pes::match_steps {
namespace {

constexpr auto kSubstitution = {Step::kNoteTheStop, Step::kCut, Step::kSubstitutionScene};
constexpr auto kSubstitutionAfterReplay = {Step::kNoteTheStop, Step::kWipe, Step::kSubstitutionScene};

void AddBooking(StepList& steps, const Stoppage& stoppage, const Shown& shown) {
  AddScene(steps, stoppage, true);
  if (shown.advantage_was_signalled) steps.Add(Step::kReplayOfAdvantageFoul);
}

void AddUnknownScene(StepList& steps, const Shown& shown) {
  if (shown.has_scene_0x0A && !shown.card_is_due && !shown.man_is_hurt) steps.Add(Step::kUnknownScene_0x0A);
}

}  // namespace

Programme ProgrammeOf(Restart restart) {
  switch (restart) {
    case Restart::kKickOff: return Programme::kKickOff;
    case Restart::kThrowIn: return Programme::kThrowIn;
    case Restart::kGoalKick: return Programme::kGoalKick;
    case Restart::kCorner: return Programme::kCorner;
    default: return Programme::kFoul;
  }
}

std::optional<Step> SceneOf(const Stoppage& stoppage, bool card_is_due) {
  switch (stoppage.reason) {
    case Reason::kMatchBegins: return std::nullopt;
    case Reason::kGoal: return Step::kGoalScene;
    case Reason::kFoul:
      if (stoppage.is_offside_goal) return Step::kGoalScene;
      if (card_is_due) return Step::kBookingScene;
      return stoppage.is_offside ? Step::kBallOutScene : Step::kFoulScene;
    default: break;
  }
  if (stoppage.restart == Restart::kPeriodEnd) return Step::kPeriodEndScene;
  const bool is_restart = stoppage.restart >= Restart::kKickOff && stoppage.restart <= Restart::kPenalty;
  return is_restart && card_is_due ? Step::kBookingScene : Step::kBallOutScene;
}

void AddScene(StepList& steps, const Stoppage& stoppage, bool card_is_due, bool fades_in_first) {
  steps.Add(Step::kNoteTheStop);
  if (fades_in_first) steps.Add({Step::kFadeInAtKickOff, Step::kReleaseMatch});
  if (const auto scene = SceneOf(stoppage, card_is_due)) steps.Add(*scene);
  if (!fades_in_first) steps.Add(Step::kReleaseMatch);
}

Step AddOffside(StepList& steps, const Stoppage& stoppage, const Shown& shown) {
  AddScene(steps, stoppage, false);
  steps.Add(Step::kWipe);
  if (!shown.is_fast_forward) {
    steps.Add(Step::kReplay);
    if (shown.man_is_hurt) steps.Add(Step::kHurtManScene);
    steps.Add(Step::kReplayOfThirdClip);
  }
  if (shown.card_is_due) AddBooking(steps, stoppage, shown);
  if (shown.card_is_due ? shown.substitution == Shown::kWithScene : shown.substitution != Shown::kNobody)
    steps.Add({Step::kNoteTheStop, Step::kSubstitutionScene});
  return Step::kFadeInSlowly;
}

Step AddFoul(StepList& steps, const Stoppage& stoppage, const Shown& shown) {
  AddScene(steps, stoppage, false);
  steps.Add(Step::kWipe);
  if (!shown.is_fast_forward) steps.Add({Step::kReplay, Step::kReplayOfThirdClip});
  if (shown.substitution == Shown::kWithScene) steps.Add(kSubstitutionAfterReplay);
  return Step::kFadeInSlowly;
}

Step AddThrowIn(StepList& steps, const Stoppage& stoppage, const Shown& shown) {
  AddScene(steps, stoppage, false);
  if (shown.card_is_due) {
    AddBooking(steps, stoppage, shown);
    if (shown.substitution == Shown::kWithScene) steps.Add(kSubstitution);
    else steps.Add(Step::kStatisticsReplay);
    return Step::kFadeInAfterBallOut;
  }
  if (shown.man_is_hurt) steps.Add(Step::kHurtManScene);
  if (shown.substitution != Shown::kNobody) steps.Add(kSubstitution);
  else steps.Add({Step::kCut, Step::kStatisticsReplay});
  return Step::kFadeInAfterBallOut;
}

Step AddGoalKick(StepList& steps, const Stoppage& stoppage, const Shown& shown) {
  AddScene(steps, stoppage, false);
  if (!shown.is_fast_forward) {
    AddUnknownScene(steps, shown);
    if (shown.has_replay || shown.man_is_down) steps.Add(Step::kWipe);
    if (shown.has_replay) steps.Add(Step::kReplay);
    if (shown.card_is_due) AddBooking(steps, stoppage, shown);
    else if (shown.man_is_hurt) steps.Add(Step::kHurtManScene);
    else if (!shown.has_replay) steps.Add(Step::kReplayOfSecondClip);
    if (shown.man_is_down) steps.Add(Step::kReplayOfThirdClip);
  }
  if (shown.has_replay) return Step::kFadeInSlowly;
  const bool booking_was_shown = shown.card_is_due && !shown.is_fast_forward;
  if (booking_was_shown ? shown.substitution == Shown::kWithScene : shown.substitution != Shown::kNobody) steps.Add(kSubstitution);
  else steps.Add(Step::kCut);
  return Step::kFadeInAfterBallOut;
}

Step AddCorner(StepList& steps, const Stoppage& stoppage, const Shown& shown) {
  AddScene(steps, stoppage, false);
  if (!shown.has_replay) {
    if (shown.card_is_due) {
      AddBooking(steps, stoppage, shown);
      steps.Add(Step::kWipe);
      return Step::kFadeInSlowly;
    }
    if (shown.man_is_hurt) {
      steps.Add(Step::kHurtManScene);
      return Step::kFadeInSlowly;
    }
    if (shown.man_is_down) steps.Add({Step::kWipe, Step::kReplayOfThirdClip});
    steps.Add(Step::kCut);
    return Step::kFadeInAtKickOff;
  }
  if (shown.is_fast_forward) {
    steps.Add(Step::kCut);
    return Step::kFadeInSlowly;
  }
  AddUnknownScene(steps, shown);
  steps.Add({Step::kWipe, Step::kReplay});
  if (shown.card_is_due) AddBooking(steps, stoppage, shown);
  else if (shown.man_is_hurt) steps.Add(Step::kHurtManScene);
  steps.Add(Step::kReplayOfThirdClip);
  return Step::kFadeInSlowly;
}

void AddPlacement(StepList& steps, Restart restart) {
  steps.Add({Step::kOfferGamePlan, Step::kCarryOutSubstitutions, Step::kListWhoPlays, Step::kChooseTakers});
  if (restart == Restart::kFreeKick) steps.Add(Step::kPlaceWall);
  steps.Add({Step::kPlacePlayers, Step::kSettlePlayers});
}

void AddAwaitKick(StepList& steps, Step fade_in) {
  if (fade_in != Step::kNothing_0x27 && fade_in != Step::kNothing_0x28) steps.Add(fade_in);
  steps.Add({Step::kAwaitCoaches, Step::kShowCaption, Step::kAwaitKick});
}

void AddShortPlacement(StepList& steps, Restart restart) {
  steps.Add({Step::kCarryOutSubstitutions, Step::kListWhoPlays, Step::kChooseTakers});
  if (restart == Restart::kFreeKick) steps.Add(Step::kPlaceWall);
  steps.Add({Step::kPlacePlayers, Step::kSettlePlayers, Step::kFadeInAtKickOff, Step::kShowCaption, Step::kAwaitKick});
}

void AddGoal(StepList& steps, const Stoppage& stoppage, const Goal& goal) {
  AddScene(steps, stoppage, false);
  if (!goal.is_fast_forward) steps.Add(Step::kReplay);
  const bool counts = !(stoppage.reason == Reason::kFoul && stoppage.is_offside_goal);
  if (counts && goal.decides_the_match) return steps.Add({Step::kDecideByThisGoal, Step::kPeriodEndScene, Step::kStartPeriodEnd});
  if (!goal.is_online) steps.Add(kSubstitutionAfterReplay);
  // PES asks here why play stopped, not how it goes on: an offside goal gets a wall.
  AddPlacement(steps, stoppage.reason == Reason::kFoul ? Restart::kFreeKick : Restart::kKickOff);
  AddAwaitKick(steps, Step::kFadeInSlowly);
}

void AddPeriodEnd(StepList& steps, const Stoppage& stoppage, bool match_is_over, bool shoot_out_follows) {
  if (match_is_over) {
    if (stoppage.reason == Reason::kForfeit) steps.Add(Step::kFadeOut);
    steps.Add(Step::kEndTheMatch);
    AddScene(steps, stoppage, false);
    steps.Add(Step::kReleaseStopNote);
    return;
  }
  AddScene(steps, stoppage, false);
  steps.Add({Step::kReleaseMatch, Step::kEndThePeriod, Step::kReleaseStopNote, Step::kFadeOut});
  if (shoot_out_follows) steps.Add({Step::kChooseTakers, Step::kShootOut_0x29});
  else steps.Add(Step::kBreak);
}

}  // namespace pes::match_steps
