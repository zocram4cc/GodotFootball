// A think's action, from choosing it to the command (PES's rules). No address of PES's here; `Man` is the man as act_adapter.hpp shows him.
#pragma once
#include "../pes_names.hpp"
#include "choose.hpp"

namespace pes::think {

using namespace pes::defence;

// A man still waiting out his reaction delay does nothing new (WAIT_TIMER), with these exceptions.
template <class Man>
int AfterTheDelay(Man& he, int action) {
  bool waits = true, fresh = true;  // fresh: the ball was struck away from his side and nothing says he should look up at once
  if (he.LastBallEventCounts() && he.AnOpponentPlayedTheBallLast()) {
    if (const int k = he.FirstBallEventThatDoesNotCount(); k != 0) {
      if (he.WasTheKeepersEventHis(k)) fresh = false;
      if (he.IsAStrikeOfHisSide(k)) {
        fresh = !he.IsHisSidesManForTheBall() && fresh;
        if (const int doing = he.Action(); doing >= kDribbleOn && doing <= kPassGet) fresh = false;
        if (he.IsKicking()) fresh = false;
      }
    }
  }
  if (he.HasAPadHand()) {
    if ((action >= kPlayLongPass && action <= kKickFeint) || action == kPlaySwitchOfPlay || action == kSliding || action == kTackle) {
      waits = false;
    } else if (fresh) {
      if (!he.TheStrikeWasPlayedToHim()) waits = false;
      if (he.PadUnknown38() && (he.Action() == kWaitTimer || he.Action() == kOverTaken)) waits = true;
    }
  }
  if (action == kPassAndGoRun || action == kOneTwoRun) waits = false;
  if (he.ActsDespiteTheDelay(action)) return action;  // may change it
  return waits ? int(kWaitTimer) : action;
}

inline constexpr float kFeintBelow_kmh = 3, kFeintWithin_deg = 23;

// What some actions turn into just before the command is made.
template <class Man>
int LastChange(Man& he, int action) {
  switch (action) {
    case kMoveStopGoal:  // standing with the ball at walking pace, turned away: a feint
      if (he.IsStandingOverTheBall() && he.HasTheBall() && he.SpeedKmh() < kFeintBelow_kmh && he.TurnedToBall() < kFeintWithin_deg) return kFeint;
      return action;
    case kTackle:
      if (!he.IsJostled() && he.MayNotTackle() && !he.IsMadeToTackle()) {
        he.NoteTheRefusedTackle();
        return kNothing;
      }
      return action;
    case kMatchUp:
      if (const int up = he.MatchUp(); up != kPress) return up;
      break;
    case kPress: break;
    default: return action;
  }
  if (!he.RegistryForbidsDelay() && he.ShouldDelayInstead()) return kDelay;
  return kPress;
}

// The whole of a think, once he has been asked to think.
template <class Man>
void Act(Man& he) {
  if (he.ATrainingDrillHoldsHim()) return he.DoScripted(kFreeTrainingBreak);
  if (!he.TakesPart()) return he.DoScripted(he.IsKeeper() && he.KeeperMayThrow() ? int(kKeeperThrowing) : int(kFreeTrainingBreak));
  if (he.ADrillDecides()) return he.DoScripted(he.TheDrillsAction());
  if (he.WaitsOutAShootOut()) return he.DoScripted(kPkNextKeeper);
  if (he.IsAtADeadBall()) {
    if (he.MayRunFreeByHisPad()) return he.DoScripted(kFreeRun);
    if (const int order = he.ScriptedOrder(); order != kNothing) return he.DoScripted(order);
    if (!he.BallIsStopped() && !he.IsBallInPlayForHim() && !he.BodyFlag()) return he.Record(kNoNote);
    return he.DoScripted(kDemoOutOfPlay);
  }
  if (he.IsAlreadyTold()) return he.Record(kNoNote);

  const int chosen = he.Choose();
  int action = chosen;
  if (he.ReactionDelay() != 0) action = AfterTheDelay(he, action);
  if (he.IsMadeToTackle()) action = kTackle;
  he.PrepareTheCommand(action);  // may change it
  action = LastChange(he, action);
  he.MakeTheCommand(action);
  if (he.IsTrapping() && !he.HasAPadHand() && !he.PadUnknownForHim() && he.HasAPadOnHisSide()) he.SetTheTouchPace();
  he.Record(action == chosen ? he.ChosenWhy() : kNoNote);
}

}  // namespace pes::think
