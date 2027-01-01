// Which action does an asked one stand for at this moment (0x1409F5360)? Set pieces have their own numbers, and in open play 0, 2 and 8 give
// way to 3 or to themselves.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::restart_action {

// World: Play(), Restart(), IsTheTaker() (0x140A3C8F0), ClipMotion(), IsTouchClip(), IsOtherClip(), ClipWord(), IsAsked63F80(), SetPieceStep(),
// IsFirstMan(), IsSecondMan().
template <typename World>
uint32_t TailAction(World& he, uint32_t asked, uint32_t action) {
  if ((asked & ~2u) == 0) {
    if (he.IsAsked63F80()) return 3;
    return he.IsTouchClip() ? 3 : action;
  }
  return asked == 8 ? asked : action;
}

template <typename World>
uint32_t ActionNow(World& he, uint32_t asked, const Numbers& n = {}) {
  uint32_t action = asked;
  if (he.Play() == n.play && he.IsTheTaker()) {
    if (action == 18) {
      const uint32_t restart = he.Restart();
      if (restart == 2) action = 100;
      else if (restart == 3) action = 98;
    } else if (action == 22) {
      const uint32_t restart = he.Restart();
      if (restart == 1) {
        if (he.ClipMotion() == 22) action = 103;
      } else if (restart == 2) {
        action = 99;
      }
    } else if (action == 24) {
      action = he.Restart() == 2 ? 101 : asked;
    }
  }
  const uint32_t play = he.Play();
  if (play == n.set_piece_play) {
    const uint32_t step = he.SetPieceStep();
    if (step == play && he.IsFirstMan() && action == 52) action = 22;
    if (step == 3 && he.IsSecondMan()) {
      if (action == 18) action = 100;
      else if (action == 22) action = 99;
      else if (action == 24) action = 101;
    }
  }
  if (play != n.play) return TailAction(he, asked, action);

  if (he.IsTheTaker() && (action == 1 || action == 63)) action = 0;
  bool fixed = false;
  if (he.Restart() == n.last_restart && he.IsTheTaker() && he.IsOtherClip() && (he.ClipWord() & 0xFF000000u) == n.plain_clip_kind) {
    fixed = true;
    action = 96;
  }
  if (!fixed && action == 0) return 0;
  return TailAction(he, asked, action);
}

}  // namespace pes::restart_action
