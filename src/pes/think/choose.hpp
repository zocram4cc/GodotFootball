// Which action a man takes when he thinks (PES's rules). No address of PES's here; `Man` is the man as choose_adapter.cpp shows him.
//
// First the source: a human's button, a restart he takes, or his brain (with the goalkeeper's brain beside it). Then what may still overrule it.
#pragma once
#include <cstdint>

#include "../pes_names.hpp"

namespace pes::think {

using namespace pes::defence;  // PES's names of actions and motions

struct Chosen {
  int action = kNothing;
  int pad = kNothing;  // the action a human's button gave
};

// PES's kinds of match that change what a man may do.
inline constexpr int kKindWithoutPressing = 3, kKindAtHisPlace = 23;
// Why this action: PES notes it (the man's +0xB5B4). Only a human's pad and the choice itself write something else.
inline constexpr int kNoNote = 24;
// A run his side ordered while he is still in his own kick: taken once the kick is this far on its way to the ball.
inline constexpr int kRunAfterKickPercent = 60;

inline bool IsFarEnoughInTheKick(int frame, int contact_frame) {
  return contact_frame != 0 && (frame >= contact_frame || contact_frame * kRunAfterKickPercent / 100 < frame);
}

// The goalkeeper's brain has its say over the other one, unless it only says to get a pass, to press or to stand where he should.
inline int KeeperOrOther(int other, int keeper, bool keeper_decides_alone) {
  if (keeper == kNothing) return other;
  if (keeper_decides_alone || other == kNothing || other == kKeeperBasePosition || keeper > kKeeperBasePosition) return keeper;
  if (keeper == kPassGet || keeper == kPress || keeper == kKeeperPress || keeper == kKeeperBasePosition) return other;
  return keeper;
}

// What the goalkeeper's brain says while he has a reaction delay: nothing, but for what cannot wait.
template <class Man>
void DelayTheKeeper(Man& he, int& keeper) {
  if (he.ActsDespiteTheDelay(keeper)) return;  // may change what it says
  if (he.SideUnknownF2() && !he.HumanGivesTheOrder() && keeper == kKeeperPress) return;
  if ((he.Motion() == kKeeperPreJump || he.NextMotionIsAPreJump() || he.Action() == kKeeperSavingMove) && keeper == kKeeperSavingMove) return;
  keeper = kNothing;
}

// A pass or shot button of a human's: the action it stands for.
template <class Man>
Chosen FromTheButton(Man& he) {
  if (!he.ButtonIsPressed()) return {.action = kFreeRun};
  int action = he.ActionOfTheButton();
  if (he.IsKeeper() && action == kDribbleOn && he.HasCaughtTheBall()) action = kKeeperAfterCatchMove;
  if (!he.HasAPad()) return {.action = action};
  he.NoteThePad();
  return {.action = action, .pad = action};
}

// His own brain's answer (and, without the goalkeeper's, the only one).
template <class Man>
int FromHisBrain(Man& he) {
  int action = he.AskHisBrain();
  if (!he.TheBrainForTheBallAnswered() && !he.HasAHumansPad() && he.Motion() == kTrapMotion) action = kDribbleOn;
  const int kind = he.KindOfMatch();
  if (kind == kKindWithoutPressing && !he.SideHasTheBall() && action == kPress) action = kDelay;
  else if (kind == kKindAtHisPlace) action = kBasePosition;
  return action;
}

// A human takes a dead ball and has pressed nothing: he waits, or for a throw-in stands ready.
template <class Man>
int ForTheTaker(Man& he) {
  if (he.IsAThrowInHeTakes()) return he.Motion() == kThrowInLoopMotion ? int(kThrowInRotate) : int(kNothing);
  return kNothing;
}

inline bool IsAFeint(int action) { return action == kKickFeint || action == kFeint; }

// A goalkeeper's save, jump, throw or punt under way, against a new idea: kept until the ball has come or gone.
template <class Man>
int AgainstAKeepersMotion(Man& he, int action) {
  if (IsAFeint(action)) return action;
  const int8_t motion = he.Motion();
  if (!he.MayStillChange() && !he.MotionUnknownTest()) {
    he.Complain();
    return action;
  }
  const int doing = he.Action();
  if (IsAFeint(doing)) return action;
  const int contact = he.ContactFrame(), frame = he.Frame();
  if (contact != 0 && contact > frame) return doing;
  if (motion == kKeeperThrowPass && contact == 0) return doing;
  if (doing == kKeeperSnapUnder && contact >= frame && !he.MotionFlag()) return doing;
  if (doing == kKeeperBlocks && contact >= frame) return doing;
  if (he.MotionUnknownTest() && he.MotionUnknownTest2()) return doing;
  if (doing == kKeeperPreSaveOperation && motion != kKeeperPreJump) return he.PreSaveMayEnd() ? action : doing;
  if (doing == kKeeperPuntKick && motion == kStepMove) return doing;
  if (motion == kKeeperPunt && (contact == 0 || frame < he.LastTouchFrame())) return doing;
  he.NoteTheChange();
  return action;
}

// What he is already doing is kept while its motion still runs.
template <class Man>
int KeptAction(Man& he, int action) {
  const int8_t motion = he.Motion();
  if (IsAKeepersSave(motion) || motion == kKeeperThrowPass) return AgainstAKeepersMotion(he, action);
  if (const int doing = he.Action(); doing == kKeeperPreSaveOperation || doing == kKeeperPuntKick) return AgainstAKeepersMotion(he, action);
  if (motion == kKeeperPunt && action != kKickFeint) {
    if (he.ContactFrame() == 0 || he.Frame() < he.LastTouchFrame()) return he.Action();
    return action;
  }
  if (he.Action() == kKeeperDropBall && motion != kKeeperDropBallMotion) return he.Action();
  const bool penalty = he.IsAPenaltyBeingTaken();
  if ((he.LastBallEventIsOfAPenalty() || penalty) && motion == kStepMove) {
    const int doing = he.Action();
    if (doing == kKeeperCatches || doing == kKeeperDeflects || doing == kKeeperPkSaving) return doing;
  }
  return action;
}

// Which action he takes this think.
template <class Man>
int ChooseAction(Man& he) {
  he.Note(kNoNote);
  int keeper = kNothing;
  if (he.IsKeeperOnGuard()) {
    keeper = he.AskTheKeepersBrain();
    if (he.ReactionDelay() != 0) DelayTheKeeper(he, keeper);
    if (he.BallIsStopped()) keeper = kKeeperBasePosition;
  }
  Chosen chosen;
  if (he.HasAButton()) {
    he.DropTheBrainForTheBall();
    chosen = FromTheButton(he);
  } else {
    chosen.action = he.IsAHumanTakingADeadBall() ? ForTheTaker(he) : FromHisBrain(he);
  }
  int action = KeeperOrOther(chosen.action, keeper, keeper != kNothing && he.KeeperDecidesAlone());
  if (!he.HasAHumansPad() && (he.Order() == kSpaceRunChance || he.Order() == kOneTwoRun) && he.IsKicking() &&
      IsFarEnoughInTheKick(he.Frame(), he.ContactFrame()) && !he.WouldKick(action))
    action = he.Order();
  action = KeptAction(he, action);
  if (chosen.pad != action) he.Note(kNoNote);
  action = he.AdjustForTheRestart(action);
  if (he.IsKeeper()) action = he.AdjustForTheKeeper(action);
  if (!he.WaitsInALoop() && (he.LastBallEventFlag2D() || he.IsInPlay()) && he.IsTheManAfterTheKick() && action != kFreeTrainingBreak) action = kPkAfterKicker;
  if (he.BallIsStopped() && he.StoppedForTheFirstReason() && he.SomeoneElseHoldsTheBall() && action == kBasePosition) action = kDemoMove;
  return action;
}

}  // namespace pes::think
