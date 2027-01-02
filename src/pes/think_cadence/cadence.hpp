// How often a man thinks: PES's rules. Each frame it answers for each of the 22 whether he makes up his mind anew or goes on with what he was told last.
// No address of PES's here. `Man` is one man in one frame as pes_adapter.cpp shows him: a question costs a call into the match, so it is asked only
// when a rule comes to it, in PES's order.
#pragma once
#include <cmath>

#include "../pes_names.hpp"
#include "numbers.hpp"

namespace pes::think_cadence {

using namespace pes::defence;  // PES's names of actions and motions

inline constexpr int kNever = 0, kEveryFrame = 1;

// His turn in this frame: the men of one rhythm do not all think at once.
inline bool IsHisFrame(int every, int frame, int man) { return uint32_t(frame) % uint32_t(every) == uint32_t(man % every); }

// A run without the ball, or meeting a cross: what may be thought over while the ball is not his business.
inline bool IsOnARun(int action) {
  return (action >= kSpaceRunSecondLine && action <= kDiagonalRun) || action == kPassAndGoRun || action == kOneTwoRun || action == kOverlapSideback ||
         action == kTeammateMoving || action == kCenteringGet;
}

// An order that does not wait for his turn.
inline bool IsUrgent(int order) { return order == kDelay || order == kPress || order == kMark || order == kMatchUp; }

// A man of the field whom nothing above has settled.
template <class Man>
int FieldManThinksEvery(Man& he, const Numbers& n) {
  if (he.BrainForTheBallIsOn()) return kEveryFrame;
  const int order = he.Order(), action = he.Action();
  // A new order he has not taken up, or none while he is not yet going to his place.
  if (order != action && order != kNothing) return kEveryFrame;
  if (order == kNothing && action != kBasePosition) return kEveryFrame;
  if (action == kPassGet || action == kLineBreak || action == kDelay || action == kPress || action == kDelayMark) return n.waiting_or_pressing_every;
  if (IsOnARun(action) && action != kDiagonalRun && he.IsNearTheDefencesLine(n.near_the_line)) return n.marking_every;
  if (action == kMark) return n.marking_every;
  if (IsUrgent(order)) return kEveryFrame;
  if (he.IsHisSidesManForTheBall()) return kEveryFrame;
  return n.otherwise_every;
}

// The goalkeeper in a save, a jump or the like, or going out.
template <class Man>
int BusyKeeperThinksEvery(Man& he, const Numbers& n) {
  if (he.AnotherTouchedTheBallNow()) return kEveryFrame;
  if (he.LastBallEventIsAShot()) return kEveryFrame;
  if (const int action = he.Action(); action == kKeeperSavingMove || action == kKeeperPress) return kEveryFrame;
  if (he.FlagOfHis() || he.SideFlagForTheKeeper()) return kEveryFrame;
  if (IsAKeepersSave(he.Motion()) && he.IsPastTheContact()) return kEveryFrame;
  if (n.ball_in_reach_squared > he.SquaredToTheBallAhead()) return kEveryFrame;
  if (!(n.ball_close_squared > he.SquaredFromTheBall())) return n.far_in_a_save_every;
  const float to_him = he.BearingFromTheBall(), ball = he.BallHeading(), his = he.Course();
  if (n.flies_at_him > std::abs(he.Difference(to_him, ball))) return kEveryFrame;
  return std::abs(he.Difference(to_him, his)) > n.runs_at_it ? kEveryFrame : n.far_in_a_save_every;
}

template <class Man>
int KeeperThinksEvery(Man& he, const Numbers& n) {
  const bool save = IsAKeepersSave(he.Motion());
  // In the frame after the ball was played he lets it be seen first.
  if (he.BallEventAge() <= 1 && !save && he.LastOrder() != kClear) return kNever;
  const int8_t motion = he.Motion();
  const int action = he.Action();
  if (motion == kKeeperThrowPass || motion == kKeeperPunt || (action == kKeeperPuntKick && motion == kStepMove)) return kEveryFrame;
  if (save || motion == kKeeperPreJump || action == kKeeperSavingMove || he.FlagOfHis() || action == kKeeperPress) return BusyKeeperThinksEvery(he, n);

  const int far = he.TicksASecond() / n.far_times_a_second;
  if (he.BrainForTheBallIsOn() || action == kKeeperAfterCatchMove || he.IsAShootOut()) return kEveryFrame;
  const float x = he.BallAhead().x;
  if (!(std::abs(x) >= he.HalfLength() / n.his_third)) return far;
  if ((0 > x ? -1.0f : 1.0f) == he.Forward()) return far;
  if (he.LastBallEventIsAShot()) return kEveryFrame;
  if (n.ball_near > he.FromTheBallAhead()) return kEveryFrame;
  return float(he.TicksASecond() * n.ball_wait_s) > he.BallTimeToHim() ? kEveryFrame : n.ball_a_while_away_every;
}

// Every how many frames he thinks: 0 not at all, 1 every frame.
template <class Man>
int ThinksEvery(Man& he, const Numbers& n = kPes) {
  if (he.IsSteeredByHuman()) {
    const int action = he.Action();
    if (action != kDelay && action != kPress && action != kKeeperPress) return kEveryFrame;
    if (he.ReactionDelay() == 0) return kEveryFrame;
  }
  if (he.IsARestartTakerAtARestart()) return kEveryFrame;
  const bool keeper = he.IsKeeper();
  if (he.BallIsStopped() || he.BodyFlag()) return kEveryFrame;
  if (!keeper && he.IsTheFirstFrameOfPlay()) return kEveryFrame;
  if (he.HasNeverThought()) return kEveryFrame;
  if (he.IsHeldBack()) return kNever;

  if (he.ReactionDelay() == 0) {
    if (he.Action() == kWaitTimer) return kEveryFrame;
    if (keeper && he.MotionFlag()) return kEveryFrame;
  } else {
    if (!keeper) return kEveryFrame;
    if (he.MotionFlag()) return kEveryFrame;
  }

  // Is the ball his business? Until the side has had a think of its own, or just after a mate's pass to somebody else, only a run is thought over.
  bool only_a_run = !he.SideHasThought() && !he.HasTheBall() && !he.IsHisSidesManForTheBall() && !keeper;
  if (!only_a_run && he.SideHasTheBall() && he.LastBallEventIsAStrike() && !he.IsHisSidesManForTheBall() && !he.PlayedTheBallLast() && he.TicksSinceTheStrike() <= 1) {
    if (he.IsWhomItIsPlayedTo()) return kNever;
    only_a_run = true;
  }
  if (only_a_run && !IsOnARun(he.Action())) return kNever;

  return keeper ? KeeperThinksEvery(he, n) : FieldManThinksEvery(he, n);
}

}  // namespace pes::think_cadence
