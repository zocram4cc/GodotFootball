#include "third_man.hpp"

#include <cmath>

namespace pes::second_line_search {
namespace {

constexpr int kHolePlayer = 9, kStyleThirteen = 13;

}  // namespace

bool ThirdManIsOn(Moment& moment, const Numbers& numbers) {
  if (!moment.ThereIsAPasser()) return false;
  if (moment.BallHeight() > numbers.third_highest_ball_m) return false;
  const float along = moment.Forward() * moment.Ball().x;
  if (0.0f > along || along > moment.EndOfPitch() - numbers.third_ball_short_of_end_m) return false;
  return !moment.PasserAnswersTheFlag(numbers.third_passer_flag_s);
}

Target LooksAsTarget(TargetMan& man, Moment& moment, float& off, const Numbers& numbers) {
  if (man.IsThePasser() || !man.IsAmongThoseWhoMayRun() || man.IsHeldBack() || man.HasPlayingStyle(kStyleThirteen)) return Target::kNo;
  if (std::fabs(man.Place().z) > moment.PitchLine14() + numbers.third_wide_margin_m) return Target::kNo;
  const float bearing = man.BearingFromBall_deg();
  if (std::fabs(moment.Difference_deg(moment.Heading_deg(), bearing)) > numbers.third_target_off_heading_deg) return Target::kNo;
  if (!man.Past(moment.Ball().x, man.Place().x, numbers.third_target_ahead_slack_m)) return Target::kNoAndStopLooking;
  off = std::fabs(moment.Difference_deg(moment.PasserFacing_deg(), bearing));
  if (off > numbers.third_target_off_facing_deg) return Target::kNo;
  if (man.BehindTheBall(numbers.third_not_slack_m) || !man.BehindTheBall(numbers.third_yet_slack_m)) return Target::kNo;
  if (man.PasserIsClosedOff(bearing, numbers) || man.AnOpponentCutsThePass(numbers)) return Target::kNo;
  return Target::kYes;
}

bool OpponentCuts(Opponent& opponent, const Spot& target, float bearing, Moment& moment, const Numbers& numbers) {
  const Spot he = opponent.Place();
  const float across = he.z - target.z, along = he.x - target.x;
  if (across * across + along * along > numbers.third_opponent_near_m2) return false;
  if (std::fabs(moment.Difference_deg(bearing, opponent.BearingFromBall_deg())) > numbers.third_opponent_off_line_deg) return false;
  return opponent.Cuts(numbers.third_pass_speed) >= 0.0f;
}

bool MayBeTheThirdMan(ThirdMan& man, Moment& moment, const Numbers& numbers) {
  if (man.IsThePasser() || man.IsTheTarget() || !man.MayRunAtAll() || !man.HasPlayingStyle(kHolePlayer) || !man.OrderLetsHimRun()) return false;
  const int role = man.RoleNumberNow();
  if (role < numbers.third_man_least_role || (man.RoleFourStays() && role == 4) || role > numbers.third_man_most_role) return false;
  const Spot he = man.Place(), target = man.Target(), ball = moment.Ball();
  if (he.x * moment.Forward() > moment.EndOfPitch()) return false;
  if (std::fabs(target.z - ball.z) > std::fabs(he.z - ball.z) && std::fabs(he.z - target.z) > numbers.third_man_across_when_inside_m) return false;
  if (std::fabs(he.z - target.z) > numbers.third_man_across_m) return false;
  if (std::fabs(he.z) > moment.PitchLine1C()) return false;
  if (man.Past(target.x, he.x, numbers.third_man_behind_slack_m)) return false;
  if (std::fabs(he.x - target.x) > numbers.third_man_along_m) return false;
  if (std::fabs(moment.Difference_deg(moment.Heading_deg(), man.ToTarget_deg())) > numbers.third_man_off_heading_deg) return false;
  return !(man.FromTarget_m2() > numbers.third_man_apart_m2);
}

bool MayRunTo(SpotFinder& finder, const Point& point, Moment& moment, float& apart_m2, const Numbers& numbers) {
  if (finder.Rating(point, numbers.third_spot_rating_kind) != numbers.third_spot_rating) return false;
  const Spot he = finder.Man();
  if (std::fabs(he.z - point.z) > numbers.third_spot_across_m) return false;
  const float wide = std::fabs(point.z);
  if (wide > moment.PitchLine1C() || std::fabs(finder.Target().z) > wide) return false;
  if (!finder.Past(he.x, point.x, numbers.third_spot_ahead_slack_m)) return false;
  if (std::fabs(moment.Difference_deg(moment.Heading_deg(), finder.BearingFromMan_deg(point))) > numbers.third_spot_off_heading_deg) return false;
  const float across = he.z - point.z, along = he.x - point.x;
  apart_m2 = across * across + along * along;
  if (apart_m2 > numbers.third_spot_apart_m2) return false;
  return !finder.WayIsClosed(numbers) && finder.MayGoTo(point);
}

}  // namespace pes::second_line_search
