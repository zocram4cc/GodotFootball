// The maker of BASE_POSITION's command (PES's rules): a stage it keeps, moved on by restarts and by what his body does, before the shared maker
// writes the command. No address of PES's here; `Man` is the man as pes_adapter.cpp shows him.
#pragma once

namespace pes::command_base_position {

// The stages, by PES's numbers. What the shared maker does with each is OPEN.
enum Stage : int { kStage2 = 2, kStage4 = 4, kStageAtAStoppage = 5, kStage6 = 6, kStage7 = 7, kStage8 = 8, kStage9 = 9 };

// While play waits for a restart.
template <class Man>
void MoveTheStageAtAStoppage(Man& he) {
  if (he.IsAFreeKick()) he.NoteTheFreeKick();
  if (!he.PassesTheRestartCheck() || he.HasATask()) return;
  if (he.WasAtAStoppage() && !he.TheFreeKickNoteIsSet()) {
    he.SetStage(kStage9);
    return;
  }
  he.SetStage(kStageAtAStoppage);
  he.NoteTheStoppage();
}

// While play goes on.
template <class Man>
void MoveTheStageInPlay(Man& he) {
  switch (he.Stage()) {
    case kStage2:
      if (he.BothCountsAreZero()) he.SetStage(kStage6);
      break;
    case kStageAtAStoppage:
      if (he.TheFreeKickNoteIsSet() && he.LastEventKindIsNone()) he.SetStage(kStage9);
      break;
    case kStage7:
      if (he.BothCountsAreZero()) he.SetStage(kStage8);
      break;
    case kStage9:
      if (!he.PassesTheRestartCheck()) break;
      if (he.HasATask()) he.SetStage(he.FirstCountModeIsOne() ? kStage7 : kStage2);
      else if (he.SecondCountWasZero()) he.SetStage(kStage4);
      break;
    default:
      if (he.IsInTheMotionThatStartsIt()) he.SetStage(kStage9);
  }
}

template <class Man>
void MakeTheCommandOfBasePosition(Man& he) {
  if (he.IsInPlay()) MoveTheStageInPlay(he);
  else if (he.IsAtAStoppage()) MoveTheStageAtAStoppage(he);
  he.MakeTheSharedCommand();
  he.NoteTheSecondCount();
}

}  // namespace pes::command_base_position
