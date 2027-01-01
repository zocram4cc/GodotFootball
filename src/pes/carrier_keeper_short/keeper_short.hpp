// The goalkeeper's thought of a short pass (PES's rules). No address of PES's here; `Keeper` is the man as pes_adapter.cpp shows him.
#pragma once

namespace pes::carrier_keeper_short {

// With little room, or after a second with the ball at his feet: to the mate PES finds.
template <class Keeper>
void ThinkOfAShortPass(Keeper& he) {
  he.NoteTheThought();
  constexpr int kEnoughRoom = 2;
  if (!(he.Room() < kEnoughRoom) && !he.HasHeldTheBallASecond()) return;
  if (he.FindsAMate()) he.PassToHim();
}

}  // namespace pes::carrier_keeper_short
