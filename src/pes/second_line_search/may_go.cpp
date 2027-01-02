#include "may_go.hpp"

#include <cmath>

namespace pes::second_line_search {
namespace {

float Square(float x, float z) { return z * z + x * x; }

bool AMateHasTheSpot(MayGo& ask, bool has_partner, bool hole_player, int passer, const MayGoNumbers& numbers) {
  for (int number = 0; number < 11; ++number) {
    int man = 0;
    if (!ask.IsAMateOnThePitch(number, man)) continue;
    if (has_partner && ask.IsHisPartner(man)) continue;
    if (hole_player && passer == man) continue;
    const Spot mate = ask.MatePlace(man), spot = ask.Wanted();
    if (numbers.mate_at_spot_m2 > Square(mate.x - spot.x, mate.z - spot.z)) return true;
    if (!ask.MatesOrderIsARun(number, man)) continue;
    const Spot his = ask.MatesTarget(man);
    if (numbers.mate_target_m2 > Square(spot.x - his.x, spot.z - his.z)) return true;
  }
  return false;
}

bool TooFarFromABallWonNearby(MayGo& ask, const MayGoNumbers& numbers) {
  if (ask.SideKind1() != 1) return false;
  const Spot mine = ask.Mine(), ball = ask.Ball(), spot = ask.Wanted();
  if (numbers.near_ball_m2 <= Square(mine.x - ball.x, mine.z - ball.z)) return false;
  return Square(ball.x - spot.x, ball.z - spot.z) > numbers.spot_near_ball_m2;
}

}  // namespace

bool MayRunToTheSpot(MayGo& ask, const MayGoNumbers& numbers) {
  if (!ask.SpotIsAllowed()) return false;
  if (ask.WasPickedAlone()) return true;
  const bool has_partner = ask.WasPickedWithAPartner(), hole_player = ask.IsHolePlayer();
  const int passer = ask.Passer();
  if (AMateHasTheSpot(ask, has_partner, hole_player, passer, numbers)) return false;
  if (!has_partner && !hole_player && ask.RefusedWithoutTheStyle()) return false;
  if (ask.AMateTakesTheSpot()) return false;
  if (has_partner) return true;
  if (!ask.PathIsOpen()) return false;
  if (std::fabs(ask.Mine().z) < ask.PitchLine1C() && numbers.inside_turn_deg > std::fabs(ask.TurnFromTheBall_deg())) return false;
  if (TooFarFromABallWonNearby(ask, numbers)) return false;
  if (!hole_player && ask.AnOpponentIsInTheWay(numbers)) return false;
  return !ask.ConeToTheBallIsTaken(numbers);
}

}  // namespace pes::second_line_search
