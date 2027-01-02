#include "renew.hpp"

namespace pes::renew_action {

bool MayRenew(Questions& q, const Numbers& n) {
  const float out = q.HeadingFromBall(), moving = q.HeadingMoving();
  if (q.StateKind() != n.any_way_kind && n.off_heading_degrees > q.OffTeamHeading(out) && n.off_heading_degrees > q.OffTeamHeading(moving))
    return false;
  if (n.turned_degrees > q.OffFacing(out)) return false;
  const int32_t action = q.Action();
  if (uint32_t(action - n.held_first) >= uint32_t(n.held_count)) return true;
  if (q.Other() == n.refusing) return false;
  if (q.TeamAction() != action) return false;
  const uint32_t ran = q.RunFor();
  return ran >= q.Frames(n.renew_after_s);
}

}  // namespace pes::renew_action
