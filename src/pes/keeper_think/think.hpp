// The goalkeeper's think (PES's rules): what he does this moment. No address of PES's here; `Keeper` is the goalkeeper as pes_adapter.cpp shows him,
// and he answers with an action and marks in his record.
//
// The order: a penalty or shoot-out has its own part; else a shot on its way to goal is answered first (save, dive); else he looks after what just
// happened, sets himself against a man about to shoot, and in play saves, comes out or stays.
#pragma once
#include "../pes_names.hpp"
#include "numbers.hpp"

namespace pes::keeper_think {

using namespace pes::defence;

enum class Way { kGoOn, kDone };

// Whether the shot-on-the-way part is looked at. With the team's flag (OPEN what it is) he is told to press out first.
template <class Keeper>
bool MayBeFacingAShot(Keeper& he, const Numbers&, bool& penalty_done) {
  if (he.TeamSendsHimOut() && !he.IsSteeredByButton()) {
    he.Choose(kKeeperPress);
    return he.LastEventIsAShot();
  }
  if (he.IsSteeredByButton() && he.PressesHisOwnButtons()) return false;
  if (he.IsReceiving() || he.IsReceivingHisSidesPass()) return false;
  if (he.IsAPenaltyOrShootOut()) {
    he.PenaltyPart();
    penalty_done = true;
    return false;
  }
  return true;
}

// A ball that will cross the goal line inside the goal: where it does, or nothing.
template <class Keeper>
bool IsAShotOnItsWay(Keeper& he, const Numbers& n) {
  if (!he.IsNotAlreadySaving() || !he.AnalysisExpectsAShot() || he.IsInAMotionThatForbidsIt()) return false;
  if (he.SomebodyHasTheBall() || he.TicksSinceSomethingHappened() > 1) return false;
  if (!he.IsTheBallOnThePitch() || !he.WillTheBallLeaveByTheEnd(n) || !he.IsInHisBox()) return false;
  if (he.IsTheShotInDoubt() && !(he.LastEventIsAShot() && he.WasDeflectedWidely(n))) return false;
  if (!he.FollowTheBallToTheLine(n)) return false;
  return he.IsTheCrossingInTheGoal(n);
}

// He answers a shot that would go in. Answers whether the think is over.
template <class Keeper>
Way AnswerTheShot(Keeper& he, const Numbers& n) {
  if (he.Skill() < n.skill_from && he.TicksSinceSomethingHappened() != 0 && !he.IsAlreadyDiving()) {
    he.Save();
    if (!he.HasAnAnswer()) he.Choose(kNothing);
    return Way::kDone;
  }
  he.PrepareTheDive();
  if (he.IsDivingOrJustDove()) {
    he.EndTheDiveMark();
    he.Choose(kKeeperSavingMove);
    he.Save();
    if (he.HasAnAnswer()) return Way::kDone;
    if (he.Action() != kNothing && he.Action() != kKeeperSavingMove && he.TicksSinceSomethingHappened() == 0) return Way::kDone;
    he.Choose(kKeeperSavingMove);
    if (he.HasDiveTimeLeft()) {
      he.SpendDiveTime();
      return Way::kDone;
    }
    if (he.TicksSinceSomethingHappened() != 0 || he.IsItASave()) return Way::kDone;
    return Way::kGoOn;
  }
  he.Save();
  if (he.HasAnAnswer()) return Way::kDone;
  if (he.Action() != kNothing && he.TicksSinceSomethingHappened() == 0) return Way::kDone;
  if (!he.HasDiveTimeLeft()) return Way::kGoOn;
  he.MarkTheDive();
  he.SpendDiveTime();
  if (he.IsPressingOut()) he.ComeOutOrStay();
  return Way::kDone;
}

// A man of theirs is about to shoot and he has the time: does he set himself for it?
template <class Keeper>
void SetHimselfForAShooter(Keeper& he, const Numbers& n) {
  he.FindWhoWillShoot(n);
  if (!he.MayLookAtHim()) return;
  he.LookAtTheShooter(n);
  if (!he.IsAboutToShootAtHisGoal(n)) return;
  if (!he.IsTimedRightFor(n)) return;
  he.LookAtTheBallAtHisTouch(n);
  if (!he.IsInAPlaceToSetHimself(n)) return;
  const float cone = he.ConeOfTheShot(n);
  if (cone > he.OffTheShotsLine() && n.set_himself_within_m * n.set_himself_within_m > he.SquaredToTheBall()) {
    he.Choose(kKeeperPreSaveOperation);
  } else if (n.near_his_place_m > he.FromWhereHeHeads() && cone > he.OffTheLineToHisPlace()) {
    he.Choose(kKeeperPreSaveOperation);
  }
}

// What follows, in play and out of it.
template <class Keeper>
void FinishTheThink(Keeper& he, const Numbers& n) {
  if (he.IsInPlay()) {
    he.Save();
    he.ComeOutOrStay();
    if (he.Action() == kKeeperPress) {
      if (!he.AnalysisExpectsAShot() || !he.StaysPressingOut()) {
        he.Choose(kPress);
        if (he.IsReceivingPassNow()) he.Choose(kPassGet);
      }
    } else {
      he.EndThePressMark();
    }
    if (he.IsSteeredByButton()) return;
    if (he.Action() == kKeeperPress || he.Action() == kKeeperBasePosition || he.Action() == kPress) he.MarkReady();
    if (he.Action() == kClear && !he.IsMarkedReady() && he.IsOutOfHisBox()) he.MarkReadyAfterClearing();
    if (he.IsTheBallLongInComing(n)) he.DropReady();
  } else if (he.IsBallStopped()) {
    he.Save();
  }
}

template <class Keeper>
void Think(Keeper& he, const Numbers& n = kPes) {
  he.Choose(kNothing);
  if (!he.IsTheBallInHisHalf()) return;
  he.NoteHowFarHeIsFromWhereHeHeads();
  he.ForgetHisLastAnswer();
  he.CountSinceSomethingHappened();
  he.NoteAShotPlayed();
  he.LookWhoSteersHim();

  bool penalty_done = false;
  if (MayBeFacingAShot(he, n, penalty_done) && IsAShotOnItsWay(he, n) && AnswerTheShot(he, n) == Way::kDone) return;
  if (penalty_done) return;

  he.EndTheDiveMarkOfTheShot();
  if (he.IsHeldByHisMotion()) return;
  if (he.TicksSinceSomethingHappened() != 0) {
    he.Save();
    if (!he.HasAnAnswer() && !(he.TeamSendsHimOut() && !he.IsSteeredByButton() && he.Action() == kKeeperPress)) he.Choose(kNothing);
    return;
  }
  if (he.Action() != kKeeperPress) SetHimselfForAShooter(he, n);
  FinishTheThink(he, n);
}

}  // namespace pes::keeper_think
