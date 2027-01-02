// The free kick: a shot from within range, else a cross, else a pass to a free man; the second man of a two-man kick first touches it.
#pragma once

#include "numbers.hpp"

namespace pes::restart_kicks {

// From where he shoots: the squared distance 0x140A71460 answers against the field's three lengths (+0x14, +0x10, +0xC).
// Beyond 30 m only a man with skill 8 and the leg of it tries; a dead-ball man reaches farther than others.
template <class Man>
bool ShootsFromHere(Man& he, bool in_the_box) {
  const float far = he.GoalMeasure();
  const bool from_afar = far > kNumbers.long_range_squared && he.IsALongShooter();
  he.KeepLongShot(from_afar);
  const bool dead_ball_man = !in_the_box && he.IsADeadBallMan();
  he.KeepDeadBallMan(dead_ball_man);
  if (he.Reach(0x14) > far) return true;
  if (he.Reach(0x10) > far) return in_the_box || from_afar || dead_ball_man;
  return he.Reach(0xC) > far && from_afar;
}

// The aim: two thirds of the field's +0xC up, towards the side the other man of 0x140A62690 does not stand on. A man who
// shoots from afar aims at half the width, another at seven tenths.
template <class Man>
void ShootFreeKick(Man& he, bool from_afar) {
  if (he.IsTheTwoManKick() && !he.IsSteeredPair() && he.IsTouchedFirst()) {
    he.AnswerTouch();
    return;
  }
  float across = 0.f;
  const float height = he.AimHeight();  // taken before the other man is asked for, as PES does
  const float depth = he.AimDepth();
  const uint32_t other = he.MarkedOut();
  if (other <= kNumbers.kNoMan) {
    const float z = he.SideOfTheOther(other);
    const float away = across > z ? -1.f : 1.f;
    across = he.GoalWidth() * (from_afar ? kNumbers.aim_z_long : kNumbers.aim_z_placed);
    across = across * away;
  }
  he.AnswerShot(depth, height, across, from_afar);
}

// A side that builds up short, its ball far enough back, first looks for a free mate nearby, nearest first.
template <class Man>
bool ShortFreeKick(Man& he) {
  he.ListTheMates();
  for (int k = 0; k < kNumbers.kTeamSize; ++k) {
    const uint32_t mate = he.NearMate(k);
    if (mate > kNumbers.kNoMan || !he.IsOnThePitch(mate)) continue;
    if (!he.CanReach(mate % kNumbers.kTeamSize) || he.PassRating(mate) <= 3) continue;
    if (he.NearestOpponentSquared(mate) > kNumbers.free_mate_within_squared) continue;
    const float limit = he.AheadMeasure(he.Player()) + kNumbers.free_mate_ahead_margin;
    if (he.AheadMeasure(mate) > limit) continue;
    const uint32_t opponent = he.OpponentNearest(mate);
    if (opponent <= kNumbers.kNoMan) {
      he.LookAtTheTwo(mate, opponent);
      const float now = he.Apart(), soon = he.ApartInAMoment();  // PES works both out before it looks at either
      if (kNumbers.clear_of_him_squared > now || kNumbers.clear_of_him_squared > soon) continue;
    }
    he.AnswerPass(mate, kFeet);
    return true;
  }
  return false;
}

// Nobody found: he looks at the mates in turn, for 4 s (2 s when called on), and takes the first he can play to after a patience of
// 2 s on top; when that runs out he plays the second man, or kicks it into the cross.
template <class Man>
void WaitForAMate(Man& he) {
  const bool called = he.IsCalled();
  const float look = called ? kNumbers.free_look_called_s : kNumbers.free_look_s, patience = kNumbers.free_patience_s;
  const uint32_t code = he.BallCode();
  if (Whole(he.TicksPerSecondF() * look + kNumbers.half) >= he.Waited()) return;
  if (code > 22 || !((kNumbers.ball_codes >> code) & 1)) return;
  he.ListTheMates();
  for (int k = 0; k < kNumbers.kTeamSize; ++k) {
    const uint32_t mate = he.NearMate(k);
    if (mate > kNumbers.kNoMan || !he.IsOnThePitch(mate) || !he.CanReach(mate % kNumbers.kTeamSize)) continue;
    if (he.NearestOpponentSquared(mate) > kNumbers.free_mate_within_squared) continue;
    if (he.TicksOf(look + patience) > he.Waited()) {
      if (he.PassRating(mate) < kNumbers.free_pass_open || he.InterceptionOf(mate) > kNumbers.interception_at_most) continue;
    }
    he.AnswerPass(mate, kFeet);
    return;
  }
  const float all = look + patience;
  const bool has_waited_enough = Whole(he.TicksPerSecondF() * all + kNumbers.half) < he.Waited();
  if (!has_waited_enough && !called) return;
  if (he.IsTheTwoManMatch() && he.SecondTaker() <= kNumbers.kNoMan)
    he.AnswerPass(he.SecondTaker(), kFeet);
  else
    he.AnswerHitItAnywhere();
}

template <class Man>
void PassFreeKick(Man& he) {
  if (he.IsTheBallOutWide()) {
    const uint32_t man = he.CrossOfTheWing();
    if (man <= kNumbers.kNoMan) {
      he.AnswerPass(man, kIntoTheCross);
      return;
    }
    WaitForAMate(he);
    return;
  }
  if (he.BuildsUpShort() && !(kNumbers.short_unless_tick_below > he.MatchValue14B8()) && ShortFreeKick(he)) return;
  const uint32_t man = he.LongChoice();
  if (man > kNumbers.kNoMan) {
    WaitForAMate(he);
    return;
  }
  he.AnswerPass(man, kFeet);
  he.MakeItTheCrossIfWideAndAhead();
}

// He waits 3 s and for his second thought.
template <class Man>
void FreeKick(Man& he) {
  he.LookUpTheTaker();
  if (Whole(float(he.TicksPerSecond()) * kNumbers.free_wait_s) > he.Waited()) return;
  if (he.Thoughts() < uint32_t(kNumbers.free_thoughts_at_least)) return;
  he.FindWhoIsSteered();
  if (he.MayShoot()) {
    const bool in_the_box = he.IsBallInFrontOfTheGoal();
    if (ShootsFromHere(he, in_the_box)) {
      ShootFreeKick(he, he.LongShot());
      return;
    }
  }
  PassFreeKick(he);
}

}  // namespace pes::restart_kicks
