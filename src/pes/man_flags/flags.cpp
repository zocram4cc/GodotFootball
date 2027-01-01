#include "flags.hpp"

namespace pes::man_flags {

void Flag(Questions& q, const Numbers& n) {
  q.Byte0();
  q.Byte1();
  q.Set(2, q.Byte2());
  q.Set(4, q.InPlay());
  const bool free = q.InAFreeRecord();
  q.Set(3, free);
  const uint32_t ball_man = q.BallMan();
  if (!free || !q.Asks3C950()) return;

  const uint32_t stopped = q.StoppedFrames();
  if (stopped < n.at_once_frames) return q.Set(4, 1);
  if (stopped >= q.Frames(n.late_seconds)) return;

  bool his = false;
  if (ball_man <= 21) his = q.IsBallMan(ball_man) || q.NearHisOpponentWithBall(ball_man, n.opponent_m);
  q.Read();
  if (q.IsTeamChaser()) {
    his = true;
    if (q.FacingAway(n.facing_degrees)) {
      if (q.FromBall2() > n.turned_away_near_m2) his = false;
    } else if (q.FromBall2() > n.near_m2) {
      his = false;
    }
    // Only of the chaser does PES ask the events.
    if (ball_man > 21 && q.RecordSaysHim()) return;
  }
  if (his && q.MotionAllows()) q.Set(4, 1);
}

}  // namespace pes::man_flags
