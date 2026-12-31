// The thought of carrying the ball on (PES's rules): which way, how, or which move on the spot. No address of PES's here; `Man` is the man as
// pes_adapter.cpp shows him, and the answer is written through him.
#pragma once
#include <cmath>

#include "numbers.hpp"

namespace pes::carrier_dribble {

// Another way for a man who would turn far: away from an opponent near him, or towards the other side's penalty spot.
template <class Man>
void LookForRoom(Man& he, const Numbers& n) {
  const float turn = he.TurnFromHisRun(he.Way()), size = std::fabs(turn);
  if (!(size > n.looks_for_room_beyond_deg)) return;
  const auto nearest = he.NearestOpponent();
  const float space = he.SpaceScale();  // 1 at the back, 0 from the other box on
  if (!nearest.Exists()) return;
  constexpr float kPercent = 100;
  const float room = space * kPercent * n.room_more_m / kPercent + n.room_least_m;
  if (room * room > nearest.squared_distance) {
    const float to_him = he.TurnFromHisFacing(he.BearingToOpponent(nearest));
    if (!(size > n.turns_back_deg) && (turn < 0) != (to_him < 0)) return;  // he turns to the other side already
    if (!(size + n.past_the_opponent_deg > std::fabs(to_him))) return;
    he.TryTheWay(to_him < 0 ? n.turns_away_deg : -n.turns_away_deg);
  } else if (size > n.turns_away_deg) {
    const bool heads_elsewhere = he.HeadsMoreThanOffHisFacing(n.off_his_line_deg);
    if (!he.IsOutsideTheGoalArea() || heads_elsewhere) return;
    const float to_the_spot = he.TurnFromHisFacing(he.BearingToTheirSpot());
    if (!(std::fabs(to_the_spot) > n.spot_is_off_deg)) return;
    if ((turn < 0) == (to_the_spot < 0) && !(size > n.turns_back_deg)) return;
    he.TryTheWay(to_the_spot < 0 ? -n.turns_away_deg : n.turns_away_deg);
  }
}

// A move on the spot: he has room around him, faces where he is going and the attack is in its third stage.
template <class Man>
bool MayShowATrick(Man& he, const Numbers& n) {
  return he.TrickPause() == 0 && he.IsSomebodys() && !he.ShotIsBlocked() && he.MayTrick() && he.Stage() == 3 &&
         he.FacesWithinOfHisCourse(n.shows_a_trick_within_deg) && !he.OpponentsInTheSecondRing();
}

template <class Man>
void ShowATrick(Man& he, const Numbers& n) {
  if (!he.OpponentsInTheThirdRing() && he.HasAFeint())
    he.Trick(he.Moment() < n.early_before ? kTrickEarly : kTrickLate, false, he.WayWrapped());
  else
    he.Trick(kTrick, true, he.WayWrapped());
  he.StartTheTrickPause(n);
}

// Whether he may go past a man (and keeps at it once he has started).
template <class Man>
bool MayTakeThemOn(Man& he, const Numbers& n) {
  if (!he.MayTrick() && !he.IsTakingThemOn()) return false;
  const float off_his_course = he.OffHisCourse();
  if (he.IsInAMove() || !he.HoldsHisTarget() || he.IsGoalkeeper()) {
    he.StopTakingThemOn();
    return false;
  }
  if (he.IsTakingThemOn()) return true;
  return n.takes_on_within_deg > off_his_course && he.UnknownB48() <= 1 && he.Stage() >= 3 && !he.IsJostled() && !he.PlansACross() &&
         he.BlockersAhead(n) <= n.blockers_at_most && he.IsOneToTakeThemOn();
}

template <class Man>
void ThinkAnew(Man& he, const Numbers& n) {
  he.NoteThatHeThinks();
  if (he.LetsItRun()) return;
  const float weight = he.Weight(n);
  he.LookForTheWay(weight);  // the way, against the opponents listed (PES's 0x14212EC20)
  if (!he.IsGoalInFrontAndClose()) LookForRoom(he, n);
  if (!he.HasAWay()) return;
  if (MayShowATrick(he, n)) {
    ShowATrick(he, n);
  } else if (!(MayTakeThemOn(he, n) && he.TakesThemOn())) {
    if (he.ChopsBeforeACross(n)) return;
    const int move = he.HowToCarry(weight, n);  // may change the way
    he.Carry(move, he.WayWrapped());
  }
}

// The whole thought.
template <class Man>
void Dribble(Man& he, const Numbers& n = kPes) {
  he.CountThePauses(n);
  he.ListTheOpponents(n);
  if (!he.KeepsHisAnswer(n)) ThinkAnew(he, n);
  he.GiveTheAnswer();
}

}  // namespace pes::carrier_dribble
