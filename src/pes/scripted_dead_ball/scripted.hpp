// Whether a man is still in the dead ball's script (true) or already thinks for himself (false): PES 0x1409246A0. He is let go when
// the ball is near him and live; the script takes him again after a count of ticks.
#pragma once

#include <cstdint>

#include "numbers.hpp"

namespace pes::scripted_dead_ball {

// The count runs from the moment he was let go: two seconds free, then scripted again, and five seconds to the next time.
template <class Man>
bool CountTheLetGo(Man& he, bool scripted) {
  if (!scripted && he.Count() == 0) he.SetCount(he.TicksPerSecond() * uint32_t(kNumbers.free_for_s));
  if (he.Count() == 0) return scripted;
  he.SetCount(he.Count() - 1);
  if (he.Count() != 0) return scripted;
  he.SetCount(he.TicksPerSecond() * uint32_t(kNumbers.scripted_again_s));
  return true;
}

template <class Man>
bool BallInPlayLetsHimGo(Man& he, bool side_is_soon) {
  if (kNumbers.near_m > he.Apart() && side_is_soon && he.BallSpeed() > kNumbers.fast_ball) return false;
  if (he.BallHeight() > kNumbers.high_ball_m && kNumbers.near_m > he.FlatFromTheLanding()) return false;
  return true;
}

template <class Man>
bool BallOutLetsHimGo(Man& he, bool side_is_soon) {
  const float far = he.FromTheLanding();
  if (kNumbers.near_outside_m > far && side_is_soon && he.BallHeight() > kNumbers.high_ball_m) return false;
  if (!he.IsTheLandingWithinLength() || !he.IsTheLandingWithinWidth()) return true;
  return !(kNumbers.near_m > far);
}

// A man of a pad: once he reaches his mark, or looks away from the ball, the script keeps him.
template <class Man>
bool PadKeepsHim(Man& he, bool scripted) {
  if (!he.HasPads()) return scripted;
  if (he.IsAtAPad() && he.HasAnAction()) {
    if (kNumbers.by_his_target_m > he.FromHisMark()) he.Latch();
  } else if (!he.IsAtAPad() && he.IsPadRestart()) {
    if (he.ClipLatches()) he.Latch();
    if (he.DegreesOffTheBall() > kNumbers.facing_within) he.Latch();
  }
  return he.IsLatched() ? true : scripted;
}

template <class Man>
bool IsStillScripted(Man& he) {
  he.LookHimUp();
  if (he.ScriptAction() == kNumbers.action_scripted) return true;
  if (he.HasAClip() && !he.AsksTheClip()) return false;
  if (!he.HasEverything()) return true;
  if (he.IsADeadBallTakersMoment()) return he.TakerStaysScripted();
  const float apart = he.MeasureApart();
  const bool side_is_soon = he.IsHisSideSoon(kNumbers.side_soon_s);
  if (he.IsMatchAtOne()) return true;
  if (he.IsMatchThreeOrFive()) return true;
  bool scripted = true;
  const float speed = he.MeasureBallSpeed();
  if (!(he.RestartKind() == kNumbers.restart_kind_7 && kNumbers.slow_ball >= speed && apart > kNumbers.at_the_ball_m)) {
    if (he.IsBallWithinLength() && he.IsBallWithinWidth()) {
      scripted = BallInPlayLetsHimGo(he, side_is_soon);
      if (he.Clip() != kNumbers.clip_a && he.Clip() != kNumbers.clip_b) scripted = CountTheLetGo(he, scripted);
    } else {
      scripted = BallOutLetsHimGo(he, side_is_soon);
    }
  }
  return PadKeepsHim(he, scripted);
}

}  // namespace pes::scripted_dead_ball
