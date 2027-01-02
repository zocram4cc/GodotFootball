// Is this the other side's man on the ball (PES 0x14052C440)? The holder 0x140A627E0 names; without one the man the other side keeps
// (+0x78); without that the man the last ball event belongs to.
#pragma once

#include <cstdint>

#include "numbers.hpp"

namespace pes::their_ball_man {

template <class Ask>
bool IsTheirBallMan(Ask& ask, uint32_t man) {
  if (man > kNumbers.last_man) return false;
  const uint32_t holder = ask.Holder();
  if (holder <= kNumbers.last_man) return holder == man;
  const uint32_t kept = ask.OtherSidesMan();
  if (kept <= kNumbers.last_man) return kept == man;
  const uint32_t last = ask.LastEventsMan();
  return last <= kNumbers.last_man && last == man;
}

}  // namespace pes::their_ball_man
