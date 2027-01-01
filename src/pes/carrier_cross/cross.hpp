// The thought of a cross (PES's rules). No address of PES's here; `Man` is the man as pes_adapter.cpp shows him.
#pragma once

namespace pes::carrier_cross {

struct Numbers {
  float faces_the_middle_within_deg = 130;  // he faces within this of the middle of the pitch, level with him
  float lane_length_m = 5;                  // nobody in this lane from a metre before the ball towards the goal
  float lane_angle_deg = 30;
  float lane_width_m = 2;
  float opponent_within_m = 4;              // meeting a ball not yet his: an opponent this close to it when he can play it
  float marker_within_m = 10;               // a marker of the mate this near him counts
  int taller_by = 10;                       // INF cm: a mate so much taller than his marker gets it to the head
  float carrying_far_m = 30;                // else into space only when the mate will be this near the ball ...
  float mate_ahead_m = 8;                   // ... and at most so far ahead of him
};

inline constexpr Numbers kPes;

template <class Man>
void ThinkOfACross(Man& he, const Numbers& n = kPes) {
  if (he.IsTheBallInHisOwnHalf() || !he.IsWhereToCrossFrom()) return;
  if (he.IsTurnedFromTheMiddle(n.faces_the_middle_within_deg)) return;
  if (he.IsSomebodyRightInTheWay(n)) return;
  if (he.MeetsTheBall()) {
    if (!he.IsAnOpponentAtTheBall(n)) return;
  } else if (!he.HasTheBall()) {
    return;
  }
  if (!he.FindsAManForTheCross()) return;
  he.Cross();
  if (he.IsTallerThanHisMarker(n)) he.AimAtHisHead();
  if (he.IsAimedAtHisHead()) return;
  if (!he.WillTheManBeNear(n.carrying_far_m) || he.IsTheManFartherUp(n.mate_ahead_m)) return;
  if (he.HasAPassIntoSpaceOfHisOwn()) he.SendHimIntoSpace();  // PES asks by his own number, not the mate's
}

}  // namespace pes::carrier_cross
