// The man in the middle of a kick (PES's rules): he may break it off and carry the ball instead, or turn a long kick into a pass into space.
// No address of PES's here; `Man` is the man's brain for the ball as pes_adapter.cpp shows it.
#pragma once

namespace pes::carrier_kick {

template <class Man>
void GoThroughWithTheKick(Man& he) {
  he.NoteTheKick();
  if (he.MayBreakOffNow() && he.FindsReasonToBreakOff()) he.CarryTheBallInstead();
  else he.KeepKicking();

  // A long kick in the other half: a through pass that has come up meanwhile is played instead.
  if (he.IsUpThePitch() && he.IsInALongKick() && he.ChoseACrossOrALongBall() && he.SeesAThroughPassNow()) {
    he.PlayItInstead();
  } else if (!he.HasBrokenOff()) {
    he.LeaveNoCommand();  // the kick goes on by itself
  }
  he.NoteHowItEnded();
}

}  // namespace pes::carrier_kick
