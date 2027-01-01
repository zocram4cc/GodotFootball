#include "across.hpp"

#include <cmath>
#include <cstdint>

namespace pes::second_line_search {
namespace {

constexpr float kTurn_rad = 6.2831854820251465f, kDegreesPerRadian = 57.2957763671875f, kHalfAFrame = 0.5f;
constexpr int kStyleThree = 3, kStyleFourteen = 14;  // playing styles by their bits that stay

bool IsLongEnoughAfter(AcrossMoment& moment, const Numbers& numbers) {
  const int since = int(std::fabs(float(moment.FramesSinceTheKick())));
  return since >= int(int64_t(moment.FramesASecond() * numbers.across_after_the_kick_s + kHalfAFrame));
}

// The bearing of the ball from where it was played to, 0 to 360.
float BearingToTheBall(AcrossMoment& moment, const Spot& to, const Spot& ball) {
  if (ball.z == to.z && ball.x == to.x) return 0.0f;
  float turn = moment.BearingOf_rad(ball.x - to.x, ball.z - to.z);
  if (0.0f > turn) turn += kTurn_rad;
  return turn * kDegreesPerRadian;
}

bool IsTheRightAngleAndDistance(AcrossMoment& moment, const Numbers& numbers) {
  const Spot to = moment.PlayedTo(), ball = moment.Ball();
  const float heading = moment.Heading_deg();
  const float off = std::fabs(moment.Difference_deg(heading, BearingToTheBall(moment, to, ball)));
  if (numbers.across_least_off_heading_deg > off || off > numbers.across_most_off_heading_deg) return false;
  const float along = to.x - ball.x, across = to.z - ball.z;
  return !(across * across + along * along > numbers.across_most_to_target_m2);
}

bool FitsByRoleAndStyle(AcrossMan& man, const Numbers& numbers) {
  const int role = man.RoleNumberNow();
  if (role < numbers.across_least_role) return false;
  if (man.RolesThreeAndFourStay() && role <= numbers.across_role_held_last) return false;
  return !man.IsHeldBack() && !man.HasPlayingStyle(kStyleThree) && !man.HasPlayingStyle(kStyleFourteen);
}

bool IsWhereHeCanComeIn(AcrossMan& man, AcrossMoment& moment, const Numbers& numbers) {
  const Spot he = man.Place();
  const float forward = man.Forward();
  if (forward * he.x > man.EndOfPitch()) return false;
  const float across = std::fabs(he.z - moment.Ball().z);
  if (across > numbers.across_farthest_across_ball_m || numbers.across_nearest_across_ball_m > across) return false;
  if (std::fabs(he.x - moment.Ball().x) > numbers.across_most_along_ball_m) return false;
  if (man.EndOfPitch() - numbers.across_from_end_m > forward * he.x) return false;
  if (man.Past(moment.Ball().x, he.x, numbers.across_ball_slack_m)) return false;
  return !man.BehindTheBall(numbers.across_not_slack_m) && man.BehindTheBall(numbers.across_yet_slack_m);
}

// The other side of the target than the ball, and the other half of the pitch than the ball.
bool IsOnTheFarSide(AcrossMan& man, AcrossMoment& moment) {
  const Spot he = man.Place(), to = moment.PlayedTo();
  if (SideOf(he.z - to.z) == SideOf(moment.Ball().z - to.z)) return false;
  return SideOf(he.z) != SideOf(moment.Ball().z);
}

}  // namespace

bool IsPlayedAcross(AcrossMoment& moment, const Numbers& numbers) {
  return moment.OurManHasKicked() && IsLongEnoughAfter(moment, numbers) && IsTheRightAngleAndDistance(moment, numbers);
}

bool ComesInFromTheFarSide(AcrossMan& man, AcrossMoment& moment, const Numbers& numbers) {
  if (man.IsTheKicker() || !man.MayRunAtAll() || !man.IsAmongThoseWhoMayRun() || !man.OrderLetsHimRun()) return false;
  if (!FitsByRoleAndStyle(man, numbers) || !IsWhereHeCanComeIn(man, moment, numbers) || !IsOnTheFarSide(man, moment)) return false;
  const float toward_goal = man.TowardGoal_deg();
  if (numbers.across_off_goal_deg > std::fabs(moment.Difference_deg(moment.Heading_deg(), toward_goal))) return false;
  if (man.Rank() == 0) return false;
  if (numbers.across_off_own_line_m > std::fabs(man.Place().x - man.OwnLine())) return false;
  return man.TakesTheRun();
}

}  // namespace pes::second_line_search
