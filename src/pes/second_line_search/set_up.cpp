#include "set_up.hpp"

#include <cmath>

namespace pes::second_line_search {
namespace {

bool FitsByRole(SetUpMan& man, const Numbers& numbers) {
  const int role = man.RoleNumber();
  if (role < numbers.set_up_role_always && !man.IsHolePlayer()) return false;
  if (!man.RolesThreeAndFourStay()) return true;
  return role < numbers.set_up_role_held_first || role > numbers.set_up_role_held_last;
}

// A man farther from the ball must be ahead of it, and not far from it either way.
bool IsNearEnoughToTheBall(SetUpMan& man, const Numbers& numbers) {
  const Spot he = man.Place(), ball = man.Ball();
  const float across = he.z - ball.z, along = he.x - ball.x;
  if (!(across * across + along * along > numbers.set_up_near_ball_m2)) return true;
  if (!man.Past(he.x, ball.x, 0.0f)) return false;
  if (std::fabs(ball.z - he.z) > numbers.set_up_across_ball_m) return false;
  return !(std::fabs(ball.x - he.x) > numbers.set_up_along_ball_m);
}

Spot BesideTheBall(SetUpMan& man, const Numbers& numbers) {
  const float his_side = 0.0f > man.Place().z - man.Ball().z ? -1.0f : 1.0f;
  return {0.0f, his_side * numbers.set_up_beside_ball_m + man.Ball().z};
}

}  // namespace

bool GoesOnTheSetUp(SetUpMan& man, const Numbers& numbers) {
  if (!man.IsOnThePitch() || man.IsTheManTheTeamNames()) return false;
  if (!man.HasNoTaskFromTheBench() || !man.OrderLetsHimRun() || !man.HisRunTimerIsOver()) return false;
  if (!FitsByRole(man, numbers)) return false;
  if (man.Forward() * man.Place().x > man.EndOfPitch() - numbers.set_up_short_of_end_m) return false;
  if (man.Past(man.TheirLine(), man.Place().x, numbers.set_up_offside_slack_m)) return false;
  if (!IsNearEnoughToTheBall(man, numbers)) return false;
  if (!man.Past(man.OurLine(), man.Place().x, 0.0f)) return false;
  return man.MayGoTo(BesideTheBall(man, numbers));
}

}  // namespace pes::second_line_search
