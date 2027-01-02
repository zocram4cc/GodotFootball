// At a dead ball the taker's kick is not the one of open play: which motion takes its place. Rules only; pes_adapter.cpp answers from PES's match.
#pragma once
#include <cstdint>

namespace pes::restart_motion {

inline constexpr int kMotions = 0x5E, kFirstChanged = 8, kChanged = 3;  // motions 8, 9 and 10 are the ones that get replaced
inline constexpr int kTaken = 2, kBeingTaken = 3;                       // INF: the match's state 0x116C

// False when the motion is no kick at all (PES's flags of it). `motion` may be replaced.
template <typename Match>
bool ForTheRestart(Match& m, int32_t& motion) {
  if (motion >= kMotions || !m.IsAKick(motion)) return false;
  m.LooksAtTheTaker();
  const int state = m.State();
  if (state == kTaken) {
    if (m.Restart() == 5 && m.IsTheManAt11C8()) {
      const int which = motion - kFirstChanged;
      if (which >= 0 && which < kChanged) motion = which == 0 ? 0x2A : which == 1 ? 0x29 : 0x2B;
    }
    if (m.Restart() == 2 && m.IsTheManAt11CC()) {
      if (motion == kFirstChanged) motion = 0x1C;
      else if (motion == kFirstChanged + 1) motion = 0x1B;
    }
    return true;
  }
  if (state != kBeingTaken) return true;
  const int which = motion - kFirstChanged;
  if (which < 0 || which >= kChanged) return true;
  const int32_t restart = m.Restart();
  if (restart == 5) {
    if (m.IsTheManAt1740() && m.TakersMove() == 0x22) {
      motion = m.SpecialMotion(which);
      return true;
    }
    if (!m.MayHeHaveTheRestartsMotion()) return true;
  } else {
    if (restart == 1 && (!m.IsByte1775NoneOr7() || m.TakersMove() == 0x17)) return true;
    if (!m.IsTheManAt173C()) return true;
  }
  motion = m.RestartMotion(m.Restart(), which);
  return true;
}

}  // namespace pes::restart_motion
