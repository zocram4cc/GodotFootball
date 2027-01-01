#include "post_play.hpp"

#include <cmath>

namespace pes::post_play {
namespace {

constexpr float kNearnessFrom = 10000.0f;
constexpr int kOrderAfterwards = 1, kOrderDiagonal = 0x21;
// playing styles by their bit (docs/re/pes-re-carrier-ai.md 6.1), counted where active
constexpr int kFoxInTheBox = 2, kPostPlayer = 3, kChanceMaker = 4, kClassicNo10 = 8, kAnchorMan = 11, kPlayMaker = 13, kInnerlap = 18;

uint32_t NumberOf(uint32_t man) { return man < kPlayers ? man % kTeamSize : 0; }
float Squared(float x) { return x * x; }

// Urged on with the man on the ball not one of these kinds: only the front men next to the ball are offered.
bool OnlyThoseByTheBall(Match& m, uint32_t carrier) {
  if (!m.IsUrgedOn(0)) return false;
  if (m.HasStyle(carrier, kClassicNo10) || m.HasStyle(carrier, kAnchorMan) || m.HasStyle(carrier, kPlayMaker)) return false;
  const int role = m.RoleHanded(carrier % kTeamSize);
  if (role < 4 && role != 2) return false;
  if (role == 2 && !m.HasStyle(carrier, kInnerlap)) return false;
  return !(role < int(Role::kSecondStriker) && m.HasStyle(carrier, kChanceMaker));
}

bool IsBesideTheBall(Match& m, uint32_t man, const Numbers& n) {
  return n.box_of_the_urged > std::fabs(m.Up(man) - m.BallUp()) && n.box_of_the_urged_across > std::fabs(m.Across(man) - m.BallAcross());
}

// Whether the man may be offered at all, whatever the kind.
bool HisOrderAllows(Match& m, uint32_t man) {
  const uint32_t number = NumberOf(man);
  const int order = m.Order(number);
  if (!m.HasOrderGroup(order) || order == kOrderDiagonal) return false;
  return !(order == kOrderAfterwards && m.CrossWaits(number));
}

float SquaredFromBall(Match& m, uint32_t man) { return Squared(m.Across(man) - m.BallAcross()) + Squared(m.Up(man) - m.BallUp()); }

// --- back to lay it off ---

// Running and looking up the pitch at a sprint: he is making a run, not holding a post.
bool IsSprintingForward(Match& m, uint32_t man, float off_course, const Numbers& n) {
  return n.moving_up > off_course && n.facing_up > std::fabs(m.Turn(m.AttackHeading(), m.Facing(man))) &&
         std::sqrt(m.SpeedSquared(man)) > m.PerTick(n.sprint) * n.sprint_share;
}
// His marker is where a post player can use his body: in front of the way he looks, just behind on the ball's line, or level and close.
bool HasHisMarkerWhereHeCanHoldHimOff(Match& m, uint32_t man, uint32_t marker, const Numbers& n) {
  const float ball_to_him = m.Bearing(m.BallPlace(), m.Place(man)), him_to_marker = m.Bearing(m.Place(man), m.Place(marker));
  if (m.ManInCone(marker, m.Place(man), m.AttackHeading(), n.marker_in_front, n.marker_within)) return true;
  const float dx = m.Up(man) - m.Up(marker), dz = m.Across(man) - m.Across(marker);
  if (n.marker_behind_cone > std::fabs(m.Turn(him_to_marker, ball_to_him)) && Squared(n.marker_tight) > dz * dz + dx * dx) return true;
  return !(m.Up(man) > m.Up(marker)) && !(std::fabs(dx) > n.marker_ahead_across) && !(std::fabs(dz) > n.marker_ahead_across);
}
bool AreTooFarUp(Match& m, uint32_t man, uint32_t marker, const Numbers& n) {
  const float edge = m.ThePitch().box_edge + n.past_the_box_edge;
  return m.Up(man) > edge || m.Up(marker) > edge;
}
// An opponent on the way from the passer to him, or short of him behind.
bool AnOpponentCutsTheLane(Match& m, uint32_t man, uint32_t marker, uint32_t passer, float way, float reach, const Numbers& n) {
  const int them = m.Side() == 0;
  for (int k = 0; k < int(kTeamSize); ++k) {
    const uint32_t other = uint32_t(them * int(kTeamSize) + k);
    if (other >= kPlayers || !m.IsOnThePitch(other) || other == marker || m.Up(other) > m.Up(man)) continue;
    if (std::fabs(m.Turn(way, m.BearingBetween(passer, other))) > n.lane_degrees) continue;
    if (m.InTheLane(m.Place(other), m.Place(passer), way, n.lane_width, reach)) return true;
  }
  return false;
}
// Running across and away from his marker's side: not if a man covers the way behind the marker.
bool IsPeelingIntoCover(Match& m, uint32_t man, uint32_t passer, float course, float off_course, float him_to_marker, float past_marker, float reach,
                        const Numbers& n) {
  if (n.sideways_from > off_course || off_course > n.sideways_to) return false;
  if (m.PerTickToo(n.running) > std::sqrt(m.SpeedSquared(man))) return false;
  if (n.turning_away > std::fabs(m.Turn(course, him_to_marker))) return false;
  return m.OpponentInCone(passer, past_marker, n.away_cone, reach, false, true);
}
bool AnOpponentIsGoalSideOfThePass(Match& m, uint32_t marker, uint32_t passer, float way, float ball_distance2, const Numbers& n) {
  const int them = m.Side() == 0;
  const uint32_t one = m.OtherLeftOut(them), keeper = m.Keeper(them);
  for (int nth = 0; nth < int(kTeamSize); ++nth) {
    const uint32_t other = m.InOrderOfRank(them, nth);
    if (other >= kPlayers || other == marker || other == keeper || m.Up(passer) > m.Up(other) || other == one) continue;
    const float dx = m.BallUp() - m.Up(other), dz = m.BallAcross() - m.Across(other);
    if (dz * dz + dx * dx > ball_distance2) continue;
    if (m.ManInCone(other, m.Place(passer), way, n.goal_side_cone, n.goal_side_reach)) return true;
  }
  return false;
}

}  // namespace

uint32_t WhoMay(Match& m, const Numbers& n) {
  if (!m.WeHaveTheBall() || !m.InPlay()) return 0;
  uint32_t carrier = m.Carrier();
  if (carrier >= kPlayers) {
    carrier = m.ManOfTheBall();
    if (carrier >= kPlayers || int(carrier >= kTeamSize) != m.Side() || m.CarrierLoss(carrier) > n.lost_carrier) return 0;
  }
  if (!m.PostPlayIsOn()) return 0;
  const bool by_the_ball = OnlyThoseByTheBall(m, carrier);
  uint32_t may = 0;
  for (int nth = 0; nth < int(kTeamSize); ++nth) {
    const uint32_t man = m.InOrderOfRank(m.Side(), nth);
    if (man >= kPlayers || man == carrier) continue;
    if (by_the_ball && m.RoleGiven(man % kTeamSize) >= int(Role::kSecondStriker) && IsBesideTheBall(m, man, n)) {
      may |= 1u << (man % kTeamSize);
      continue;
    }
    if (m.HasStyle(man, kPostPlayer) || m.HasStyle(man, kFoxInTheBox)) may |= 1u << (man % kTeamSize);
  }
  return may;
}

float Nearness(Match& m, uint32_t man) { return kNearnessFrom - m.DistanceToPasserSquared(man); }

float LayOffWorth(Match& m, uint32_t man, const Numbers& n) {
  if (m.EventIsAKickToHim(man) && m.SinceEvent() < int(m.FpsAsFloat() + 0.5f)) return 0.0f;
  const bool urged = m.IsUrgedOn(0);
  const Pitch pitch = m.ThePitch();
  if (!m.HasTimeOnTheBall(man, n.shadow) && pitch.box_line - n.short_of_the_box > m.Up(man)) return 0.0f;
  if (!HisOrderAllows(m, man)) return 0.0f;
  if (m.SinceLast(man, kPostPlayOrder) < uint32_t(int64_t(m.FpsAsFloat() * n.again + 0.5f))) return 0.0f;
  if (!m.BallIsBeyond(man, urged ? 0.0f : n.behind_the_ball)) return 0.0f;
  if (m.BallUp() > pitch.box_line + n.ball_short_of_box || std::fabs(m.Across(man)) > pitch.goal_area_half_width) return 0.0f;
  const uint32_t marker = m.MarkerOf(man);
  if (marker >= kPlayers) return 0.0f;

  const float course = m.Course(man), off_course = std::fabs(m.Turn(m.AttackHeading(), course));
  if (IsSprintingForward(m, man, off_course, n)) return 0.0f;
  const float ball_to_him = m.Bearing(m.BallPlace(), m.Place(man)), him_to_marker = m.Bearing(m.Place(man), m.Place(marker));
  if (!HasHisMarkerWhereHeCanHoldHimOff(m, man, marker, n) || AreTooFarUp(m, man, marker, n)) return 0.0f;
  const float distance2 = SquaredFromBall(m, man);
  if (distance2 > Squared(n.ball_far) || Squared(n.ball_near) > distance2) return 0.0f;
  if (std::fabs(m.Turn(m.AttackHeading(), ball_to_him)) > n.turned_from_goal) {
    if (!urged || pitch.box_line - n.deep_enough > m.Up(man)) return 0.0f;
  }

  const uint32_t passer = m.OurPasser();
  const float way = m.Bearing(m.Place(passer), m.Place(man));
  if (!m.HasStyle(man, kPostPlayer) && n.straight_ahead > std::fabs(m.Turn(m.AttackHeading(), way)) &&
      m.OpponentInCone(passer, m.AttackHeading(), n.ahead_cone, n.ahead_reach, false, true))
    return 0.0f;
  if (!urged && std::fabs(m.Turn(m.Facing(passer), way)) > n.passer_turned &&
      m.OpponentInCone(passer, way, n.passer_cone, n.passer_reach, false, true))
    return 0.0f;
  const float reach = std::sqrt(distance2);
  if (!urged && m.OpponentInCone(passer, way, n.way_cone, reach, false, true)) return 0.0f;
  const float past_marker = m.Bearing(m.BallPlace(), m.Place(marker));
  if (!urged && m.OpponentInCone(passer, past_marker, n.way_cone, reach, false, true)) return 0.0f;
  if (AnOpponentCutsTheLane(m, man, marker, passer, way, reach, n)) return 0.0f;
  if (IsPeelingIntoCover(m, man, passer, course, off_course, him_to_marker, past_marker, reach, n)) return 0.0f;
  if (AnOpponentIsGoalSideOfThePass(m, marker, passer, way, distance2, n)) return 0.0f;
  return Nearness(m, man);
}

bool ForACutBack(Match& m, uint32_t man, const Numbers& n) {
  if (!m.IsUrgedOn(0)) return false;
  const uint32_t carrier = m.Carrier();
  if (carrier >= kPlayers || !HisOrderAllows(m, man)) return false;
  const Pitch pitch = m.ThePitch();
  const float up = m.Up(carrier), across = std::fabs(m.Across(carrier));
  if (pitch.box_line - n.before_the_box > up || up > pitch.box_line) return false;
  if (pitch.goal_area_half_width > across || across > pitch.goal_area_half_width + n.out_beyond_goal_area) return false;
  if (!m.IsCarrying(carrier)) return false;
  const float moves = m.PerTickToo(n.carrier_moves);
  if (moves * moves > m.SpeedSquared(carrier)) return false;
  const float to_the_line = m.Across(carrier) > 0.0f ? 180.0f : 0.0f;
  if (std::fabs(m.Turn(to_the_line, m.Facing(carrier))) > n.to_the_line) return false;
  if (std::fabs(m.Turn(to_the_line, m.Course(carrier))) > n.to_the_line) return false;
  const float z = m.Across(man), wide = std::fabs(z);
  if (wide > n.central) return false;
  if ((0.0f > z ? -1.0f : 1.0f) == (0.0f > m.Across(carrier) ? -1.0f : 1.0f) && wide > std::fabs(m.Across(carrier))) return false;
  if (!m.IsPastHim(carrier, man, n.carrier_ahead) || pitch.box_line - n.man_before_the_box > m.Up(man)) return false;
  if (!m.MayStillTakePart(man)) return true;
  return m.OpponentInCone(man, m.AttackHeading(), n.room_cone, n.room_reach, false, false) && !(m.Pressure(man) >= n.marked);
}

bool ForALongBall(Match& m, uint32_t man, const Numbers& n) {
  if (!m.IsUrgedOn(2)) return false;
  const uint32_t carrier = m.Carrier();
  if (carrier >= kPlayers || !m.IsFree(man)) return false;
  const float up = m.Up(carrier);
  if (up > n.carrier_to || n.carrier_from > up) return false;
  if (n.carrier_wide > std::fabs(m.Across(carrier)) || !m.IsCarrying(carrier)) return false;
  if (std::fabs(m.Turn(m.AttackHeading(), m.Facing(carrier))) > n.carrier_looks) return false;
  if (m.RoleHanded(NumberOf(man)) != int(Role::kStriker)) return false;
  if (m.Ability(man, n.first_ability) < n.first_least || m.Ability(man, n.second_ability) < n.second_least) return false;
  const float z = m.Across(man), his = m.Up(man);
  if (std::fabs(z - m.Across(carrier)) > n.apart_across || std::fabs(z) > m.ThePitch().goal_area_half_width) return false;
  if (n.from_halfway > his || his > m.ThePitch().box_line || n.apart_along > std::fabs(his - up)) return false;
  const float pass2 = m.DistanceSquared(man, carrier);
  return !(Squared(n.pass_from) > pass2 || pass2 > Squared(n.pass_to));  // not a number passes, as PES's jumps let it
}

bool Stops(Match& m, uint32_t man, const Numbers& n) {
  if (!m.InPlay()) return true;
  const uint32_t number = NumberOf(man);
  const uint32_t age = uint32_t(m.RunAge(number));
  if (age > uint32_t(int64_t(m.FpsAsFloat() * n.lasts + 0.5f))) return true;
  const float distance2 = SquaredFromBall(m, man);
  const Kind kind = m.KindOfHisRun(number);
  const uint32_t marker = m.MarkerOf(man);
  if (marker >= kPlayers) return true;
  const uint32_t passer = m.OurPasser();
  if (passer >= kPlayers || m.Carrier() == man) return true;
  if (kind == Kind::kCutBack) {
    if (distance2 > Squared(n.cut_back_far)) return true;
    const Pitch pitch = m.ThePitch();
    if (m.BallUp() > pitch.box_line + n.cut_back_past_box) return true;
    if (pitch.goal_area_half_width + n.cut_back_goal_area > std::fabs(m.BallAcross())) return true;
  } else if (kind == Kind::kLongBall) {
    if (distance2 > Squared(n.long_ball_far)) return true;
  } else {
    if (passer != man && m.IsBeyond(man, n.ball_gone_past)) return true;
    // A marker who has let him go: he holds his post only while he holds the ball off somebody else.
    if (m.DistanceSquared(man, marker) > Squared(n.marker_close)) {
      if (m.Motion(man) != n.holding_motion) return true;
      uint32_t nearest = 0;
      const float to_nearest2 = m.NearestOpponent(man, nearest);
      if (nearest == marker || to_nearest2 > Squared(n.opponent_on_him)) return true;
    }
    if (distance2 > Squared(n.ball_far_from_him)) return true;
  }
  if (m.EventNames(man) || Squared(n.ball_on_him) > distance2) return true;
  if (age <= uint32_t(int64_t(m.FpsAsFloat() + 0.5f))) return false;
  return std::fabs(m.Turn(m.Facing(passer), m.Bearing(m.Place(passer), m.Place(man)))) > n.passer_looks_away;
}

}  // namespace pes::post_play
