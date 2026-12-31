// The thought of a long ball (PES's rules). No address of PES's here; `Man` is the man as pes_adapter.cpp shows him.
#pragma once

namespace pes::carrier_long_ball {

struct Numbers {
  float high_ball_m = 1.5f;  // in danger, a ball not at his feet counts only below this
};

inline constexpr Numbers kPes;

// Whether he thinks of one now: with the ball at his feet, or in danger also with a low ball coming.
template <class Man>
bool Thinks(Man& he, const Numbers& n) {
  if (!he.IsInDanger()) return he.HasTheBall();
  return he.HasTheBall() || !(he.BallHeight() >= n.high_ball_m);
}

// To the mate he has in mind, or finds now: to his feet if open enough for the team's way of building up, else high.
template <class Man>
void ThinkOfALongBall(Man& he, const Numbers& n = kPes) {
  if (!Thinks(he, n)) return;
  if (!he.HasAMateInMind()) {
    if (he.PlansLongOrAcross()) {
      if (!he.HasTheBall()) return;
      he.TakeTheManAimedFor();
    } else {
      he.LookForAMate();
    }
  }
  if (!he.HasAMateInMind()) return;
  if (he.MateIsOpenEnoughForHisFeet()) he.PassToFeet();
  else if (he.MayGoHigh()) he.PassHigh();
}

}  // namespace pes::carrier_long_ball
