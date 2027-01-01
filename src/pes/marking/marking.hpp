// Who marks whom without the ball: the run over a computer team that gives the MARK orders (0x140534A20) and the step inside it that
// runs PES's passes and hands a man over (0x1405346E0). The passes themselves are still translated but for the first (defender_press).
#pragma once
#include <cstddef>

#include "../defence_match.hpp"
#include "numbers.hpp"

namespace pes::marking {

constexpr uint64_t kMatchTaker = 0x173C, kMatchSecondTaker = 0x1740;  // of the match: who takes a restart, and the second man by the ball
constexpr uint64_t kMatchGoalKickKind = 0x14C4, kMatchSpot = 0x155C;  // of the match: as team_shape.hpp names them
constexpr uint64_t kTeamShape = 0xC48;       // of the match's team: what PES hands its questions about the lines
constexpr uint64_t kShapePlaces = 0x3F04;    // in it, twelve bytes a man: his place in the formation

using pes::At;
using pes::carrier::AddressOf;
using pes::defence::Order;

// PES's memory of the marking of one team (brain+0x4264), as far as these two read and write it.
struct MarkedMan {
  uint32_t target;                 // whom he marked when this was kept, or 255
  pes::carrier::Vec3 run, place;   // that man's run, metres a frame, and where he was to stand
};
static_assert(sizeof(MarkedMan) == 0x1C);

struct Marking {
  uint32_t marker_before[pes::carrier::kTeamSize];  // of each opponent, the man who marked him last time
  uint32_t marks_before[pes::carrier::kTeamSize];   // of each of ours, whom he marked last time
  int32_t to_mark[pes::carrier::kTeamSize];         // the opponents who need a man, the most advanced first
  int32_t marked_by[pes::carrier::kTeamSize];       // of each opponent, our man (0 to 10), or 255
  int32_t marks[pes::carrier::kTeamSize];           // of each of ours, the opponent (0 to 10) the passes give him, or 255
  uint8_t unknown_DC[0x108 - 0xDC];
  uint8_t available[pes::carrier::kTeamSize], unknown_113;  // of ours, may still be given a man
  uint32_t parked[pes::carrier::kTeamSize];         // of each listed opponent, a man who was to wait for him
  uint8_t unknown_140[0x1D60 - 0x140];
  MarkedMan kept[pes::carrier::kTeamSize];          // of each of ours, for where he stands (../mark_place)
  uint8_t back_men, unknown_1E95[3];  // how many the back line's depth is taken from
  float back_line_x;                  // in the world
  uint8_t set_piece_marks_held, unknown_1E9D[3];
  int32_t set_piece_bits;                // a bit an opponent: to be picked up at a set piece, and then kept (INF)
  uint16_t set_piece_men, unknown_1EA6;  // a bit an opponent
  int32_t pending[pes::carrier::kTeamSize];  // a change that waits
  int32_t pending_since[pes::carrier::kTeamSize];
  int16_t cooldown[pes::carrier::kTeamSize];
  uint8_t unknown_1F16[pes::carrier::kTeamSize], unknown_1F21[3];
  uint32_t stolen_by[pes::carrier::kTeamSize];  // the man who took an opponent off each of ours
  uint32_t unknown_1F50[pes::carrier::kTeamSize], unknown_1F7C[pes::carrier::kTeamSize];
};
static_assert(offsetof(Marking, marks_before) == 0x2C && offsetof(Marking, marked_by) == 0x84 && offsetof(Marking, marks) == 0xB0 && offsetof(Marking, available) == 0x108 &&
              offsetof(Marking, parked) == 0x114 && offsetof(Marking, kept) == 0x1D60 && offsetof(Marking, back_line_x) == 0x1E98 && offsetof(Marking, pending) == 0x1EA8 &&
              offsetof(Marking, cooldown) == 0x1F00 && offsetof(Marking, stolen_by) == 0x1F24 && sizeof(Marking) == 0x1FA8);

// What PES hands the passes with the record: both teams and the side that marks.
struct Side {
  uint64_t teams, constants;
  int32_t side;
};

// Where a man stands in the order the passes walk the opponents in, the greatest key first.
struct Listed {
  int32_t number, key;
};

// In PES's places. The last three are called with s.gpr[rsp] as PES's is at its calls.
void Mark(PesState& s, Marking& marking, const Side& side, uint64_t team, bool told_off);
void HandOver(PesState& s, Marking& marking, const Side& side, uint64_t team, uint64_t order_of_opponents);
void BackLine(PesState& s, Marking& marking, const Side& side, uint64_t team);
void WhoNeedsAMarker(PesState& s, Marking& marking, const Side& side, uint64_t team, uint64_t order_of_opponents, uint8_t& count);
void WhoMayMark(PesState& s, Marking& marking, const Side& side, uint64_t team);
void MarkByPlan(PesState& s, Marking& marking, const Side& side, uint64_t team);
void MarkAtSetPiece(PesState& s, Marking& marking, const Side& side, uint8_t count);
void GiveBackOrHandOn(PesState& s, Marking& marking, const Side& side, uint64_t team, uint8_t count);
void PairTheRest(PesState& s, Marking& marking, const Side& side, uint64_t team, uint8_t count);

}  // namespace pes::marking
