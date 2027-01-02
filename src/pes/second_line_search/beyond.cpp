#include "beyond.hpp"

#include <cmath>

namespace pes::second_line_search {
namespace {

constexpr int kStyleThirteen = 13;  // the playing style by its bit that stays

bool FitsByRole(BeyondMan& man, const Numbers& numbers) {
  const int role = man.RoleNumberNow();
  if (role < numbers.beyond_least_role || role == numbers.beyond_roles_that_stay[0] || role == numbers.beyond_roles_that_stay[1]) return false;
  return !(man.RolesThreeAndFourStay() && (role == 3 || role == 4));
}

// The carrier looking back: only a man he can find is sent past the ball.
bool CanBeFoundByTheCarrier(BeyondMan& man, BeyondMoment& moment, float turned, float apart_m2, const Numbers& numbers) {
  if (turned > numbers.beyond_carrier_turned_deg) {
    const float off = std::fabs(moment.Difference_deg(man.FromCarrier_deg(), moment.CarrierFacing_deg()));
    if (off > numbers.beyond_off_his_facing_deg && man.Past(moment.BallX(), man.X(), 0.0f)) return false;
  }
  const bool away = turned > numbers.beyond_carrier_away_deg ||
                    std::fabs(moment.Difference_deg(moment.Heading_deg(), moment.CarrierPointing_deg())) > numbers.beyond_carrier_away_deg;
  if (!away || !(numbers.beyond_carrier_close_m2 > apart_m2)) return true;
  return !(numbers.beyond_level_with_ball_m > std::fabs(man.X() - moment.BallX()));
}

}  // namespace

bool RunBeyondIsOn(BeyondMoment& moment, const Numbers& numbers) {
  if (!moment.ThereIsAManOnTheBall()) return false;
  if (moment.BallHeight() > numbers.beyond_highest_ball_m) return false;
  if (moment.Forward() * moment.BallX() > moment.EndOfPitch()) return false;
  moment.ReadDirections();
  return true;
}

bool MayRunBeyond(BeyondMan& man, BeyondMoment& moment, const Numbers& numbers) {
  if (!man.MayRunAtAll() || !man.IsAmongThoseWhoMayRun() || !man.OrderLetsHimRun()) return false;
  if (!FitsByRole(man, numbers) || man.IsHeldBack() || man.HasPlayingStyle(kStyleThirteen)) return false;
  if (man.X() * moment.Forward() > moment.EndOfPitch()) return false;
  if (man.Past(moment.BallX(), man.X(), numbers.beyond_ball_slack_m)) return false;
  if (man.BehindTheBall(numbers.beyond_behind_slack_m)) return false;
  const float apart_m2 = man.FromCarrier_m2();
  if (apart_m2 > numbers.beyond_farthest_from_carrier_m2) return false;
  const float turned = std::fabs(moment.Difference_deg(moment.Heading_deg(), moment.CarrierFacing_deg()));
  if (!CanBeFoundByTheCarrier(man, moment, turned, apart_m2, numbers)) return false;
  return !man.HasAMateBeside(numbers);
}

bool MateIsBeside(BeyondMate& mate, const Spot& man, const Numbers& numbers) {
  if (!mate.AnswersTheFlag() || mate.BehindTheBall(numbers.beyond_mate_behind_slack_m)) return false;
  const Spot his = mate.Place();
  if (std::fabs(man.x - his.x) > numbers.beyond_mate_along_m) return false;
  return !(std::fabs(man.z - his.z) > numbers.beyond_mate_across_m);
}

}  // namespace pes::second_line_search
