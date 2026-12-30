// Between PES's match and without_ball.hpp: what a man does while the other side has the ball (0x1421128D0), one of the three parts of his brain
// (0x1421019D0).
#include <cstdint>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "../think_memory.hpp"
#include "without_ball.hpp"

namespace {

using namespace pes::think;
using pes::At;

enum { RAX = 0, RCX = 1, RDX = 2 };

constexpr uint64_t kThoughtAction = 0x08;  // where this part of his brain leaves its answer

class Side : public Match {
 public:
  using Match::Match;

  int Answer(uint32_t n) {
    const uint64_t team = TeamOf(side_);
    const uint32_t nth = NumberOf(n);
    const int order = At<int32_t>(team + kTeamOrders + 4 * nth);
    if (At<int32_t>(team + kTeamPositions + 4 * nth) != 0)
      return pes::without_ball::FieldManDefends({.order = order, .has_a_man = At<uint32_t>(team + kTeamMarks + 4 * nth) < kPlayers});
    const bool taken = Play() == kSetPiece && At<int32_t>(match_ + kMatchRestart) == kFreeKick;
    const uint64_t event = Event(0);
    return pes::without_ball::KeeperDefends({.order = order,
                                             .free_kick_is_being_taken = taken,
                                             .last_ball_event_is_of_one = At<int32_t>(event + kEventRestart) == kFreeKick,
                                             .ticks_since_it = uint32_t(Since(event))});
  }
};

// (his brain's part, his turn) -> true: there is an answer
void Defend(PesState& s) {
  const uint64_t part = s.gpr[RCX];
  const Turn& turn = At<Turn>(s.gpr[RDX]);
  At<int32_t>(part + kThoughtAction) = Side(s, turn.teams, SideOf(turn.player)).Answer(turn.player);
  s.gpr[RAX] = 1;
}

}  // namespace

PES_REPLACE_ANSWERS(1421128D0, Defend, 1, {s.gpr[RCX] + kThoughtAction, 4})
