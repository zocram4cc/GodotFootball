// 0x140A6A020: which side's record and which of its two numbers, from the shoot-out's turn.
#pragma once

namespace pes::shootout_man {

// `first` is the side that began (+0x14), `turn` is +0x164. False only for turn 0 of side 0 and turn 1 of side 1.
inline bool IsTheOtherSidesTurn(int first, int turn) {
  if (turn == 0) return first != 0;
  if (turn == 1) return first != turn;
  return true;
}

}  // namespace pes::shootout_man
