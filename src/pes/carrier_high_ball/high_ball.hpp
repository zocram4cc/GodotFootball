// The thought of playing a high ball first time (PES's rules). No address of PES's here; `Man` is the man as pes_adapter.cpp shows him.
#pragma once
#include <cstdint>

namespace pes::carrier_high_ball {

struct Numbers {
  float above_his_height_m = 0.1f;    // a ball higher than he is tall and this counts as high
  float opponent_at_the_ball_m = 5;   // else: an opponent this near it, now and where he is heading
  float mate_from_their_goal_m = 15;  // the mate at least so far from their goal ...
  float marked_within_from_goal_m = 30;  // ... and, nearer than this, without an opponent ...
  float free_of_opponents_m = 10;        // ... so near him
  float away_from_the_ball_m = 3;        // nor so near the ball in a sixth of a second
  float nearest_in_s = 0.5f;             // of the rest, the one nearest the ball so far on
  float running_forward_deg = 80;        // he runs within this of the team's heading: pass him on, maybe into space
  float fast_kmh = 15;
  float ahead_m = 4;                     // else into space when this lane ahead of him is empty
  float lane_length_m = 15;
  float lane_angle_deg = 60;
  float lane_width_m = 5;
};

inline constexpr Numbers kPes;
inline constexpr uint32_t kNobody = 0xFF;

// Of the mates his side's analysis lists by him, the one who will be nearest the ball and can have it.
template <class Man>
uint32_t MateToPlayTo(Man& he, const Numbers& n) {
  uint32_t best = kNobody;
  float best_distance = -1;
  for (int i = 0; i < 11; ++i) {
    const uint32_t mate = he.NthMate(i);
    if (!he.IsAnotherMan(mate)) continue;
    if (he.IsGoalkeeper(mate) || !he.CanGetIt(mate) || !he.HasAPassToHisFeet(mate)) continue;
    const float from_goal = he.SquaredFromTheirGoal(mate);
    if (n.mate_from_their_goal_m * n.mate_from_their_goal_m > from_goal) continue;
    if (n.marked_within_from_goal_m * n.marked_within_from_goal_m > from_goal && he.HasAnOpponentNear(mate, n.free_of_opponents_m)) continue;
    if (n.away_from_the_ball_m * n.away_from_the_ball_m > he.SquaredFromTheBallInASixthOfASecond(mate)) continue;
    const float distance = he.SquaredFromTheBallIn(mate, n.nearest_in_s);
    if (!he.IsAMan(best) || best_distance > distance) best = mate, best_distance = distance, he.NoteTheBest(distance);
  }
  return best;
}

template <class Man>
void ThinkOfAHighBallFirstTime(Man& he, const Numbers& n = kPes) {
  if (he.IsTrapping() || !he.MeetsTheBall()) return;
  if (!he.IsTheBallAboveHisHead(n) && (!he.IsAnOpponentAtTheBall(n.opponent_at_the_ball_m) || he.IsRuledOutByHisGoalView())) return;
  const uint32_t mate = MateToPlayTo(he, n);
  if (!he.IsAMan(mate)) return;
  he.PlayTo(mate);
  if (!he.IsRunningForward(mate, n.running_forward_deg)) {
    he.ToHisFeet();
    return;
  }
  const bool into_space = he.IsOnHisWay(mate, n.fast_kmh) || he.IsTheWayAheadOfHimEmpty(mate, n);
  if (he.CanBeAOneTwo(mate)) he.AsAOneTwo();
  if (into_space) he.IntoSpace();
  else he.ToHisFeet();
}

}  // namespace pes::carrier_high_ball
