// Who marks whom without the ball: the run over a computer team that gives the MARK orders (0x140534A20) and the step inside it that
// runs PES's passes and hands a man over (0x1405346E0). The passes themselves are still translated but for the first (defender_press).
#pragma once
#include <cstddef>

#include "../defence_match.hpp"
#include "numbers.hpp"

namespace pes::marking {

using pes::At;
using pes::carrier::AddressOf;
using pes::defence::Order;

// PES's memory of the marking of one team (brain+0x4264), as far as these two read and write it.
struct Marking {
  uint32_t marker_before[pes::carrier::kTeamSize];  // of each opponent, the man who marked him last time
  uint32_t unknown_2C[pes::carrier::kTeamSize];     // of each of ours, whom he marked last time
  uint8_t unknown_58[0xB0 - 0x58];
  int32_t marks[pes::carrier::kTeamSize];           // of each of ours, the opponent (0 to 10) the passes give him, or 255
  uint8_t unknown_DC[0x1E94 - 0xDC];
  uint8_t unknown_1E94[4];
  float unknown_1E98;  // the back line's mean depth, set by a pass
  uint8_t set_piece_marks_held, unknown_1E9D[3];
  int32_t unknown_1EA0;
  uint16_t unknown_1EA4, unknown_1EA6;
  int32_t pending[pes::carrier::kTeamSize];  // a change that waits
  int32_t pending_since[pes::carrier::kTeamSize];
  int16_t cooldown[pes::carrier::kTeamSize];
  uint8_t unknown_1F16[pes::carrier::kTeamSize], unknown_1F21[3];
  uint32_t unknown_1F24[pes::carrier::kTeamSize], unknown_1F50[pes::carrier::kTeamSize], unknown_1F7C[pes::carrier::kTeamSize];
};
static_assert(offsetof(Marking, marks) == 0xB0 && offsetof(Marking, unknown_1E98) == 0x1E98 && offsetof(Marking, pending) == 0x1EA8 &&
              offsetof(Marking, cooldown) == 0x1F00 && offsetof(Marking, unknown_1F24) == 0x1F24 && sizeof(Marking) == 0x1FA8);

// What PES hands the passes with the record: both teams and the side that marks.
struct Side {
  uint64_t teams, constants;
  int32_t side;
};

// Where a man stands in the order the passes walk the opponents in, the greatest key first.
struct Listed {
  int32_t number, key;
};

// The two, in PES's place: `stack` is what PES's stack pointer is at its calls.
void Mark(PesState& s, Marking& marking, const Side& side, uint64_t team, bool told_off);
void HandOver(PesState& s, Marking& marking, const Side& side, uint64_t team, uint64_t order_of_opponents);

}  // namespace pes::marking
