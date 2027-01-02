#include "left_out.hpp"

namespace pes::marking_needs {

bool LeftOut(OutQuestions& q, const Numbers& n) {
  if (q.IsTheirMan40FD0()) return true;
  if (q.HasMarkerAlready()) return true;
  if (q.OffThePitch()) return true;
  if (!q.InPlay() && q.TakesOrStandsAtRestart()) return true;
  if (q.MotionStillRunning(n.motion_left_s)) return true;
  q.AheadOfHim();
  // Everybody but the keeper needs a man.
  if (!q.IsKeeper()) return false;
  const uint8_t asked = q.Asks53F90();
  if (q.Motion65()) return true;
  if (int8_t(asked) > 0) return true;
  return q.FarPastOurLineOrBall(n.keeper_past_m);
}

}  // namespace pes::marking_needs
