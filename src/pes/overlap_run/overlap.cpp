#include "overlap.hpp"

#include <cmath>

#include "../team_shape.hpp"

namespace pes::overlap_run {
namespace {

using shape::kAttackingFullBacks;
using shape::kDefensive;
using shape::kFalseFullBacks;
using shape::kWingRotation;

constexpr uint32_t kWholeSide = 0xFF;
// The latest ball event's numbers that end the choice (OPEN what they say): kind 3 with this detail at all, with the other for a man in a throw.
constexpr int kEventKind3 = 3, kDetailNobody = 3, kDetailNotTheThrower = 5, kActionThrow = 0x10, kMarkingThatTurnsHim = 4;

float SideOfPitch(float across) { return 0.0f > across ? -1.0f : 1.0f; }
float Length(const Vec3& v) { return std::sqrt(v.y * v.y + v.x * v.x + v.z * v.z); }
bool RunsFasterThan(Match& m, uint32_t man, float kmh) {
  const Vec3 v = m.Velocity(man);
  const float limit = m.PerTick(kmh);
  return v.y * v.y + v.x * v.x + v.z * v.z > limit * limit;
}
uint32_t NumberOf(uint32_t man) { return man < kPlayers ? man % kTeamSize : 0; }

// --- fit to set off ---

bool MayTakePartAtAll(Match& m, uint32_t man) {
  return !m.IsTheSidesManForTheBall(man) && !m.IsOrdered(kDefensive, man) && !m.IsDown(man) && m.IsOnThePitch(man);
}
bool PlaysOnAFlank(Role role) { return role == Role::kFullBack || role == Role::kSideMidfielder || role == Role::kWinger; }

// The attack level says how far up the man on the ball must be.
bool ManOnTheBallIsFarEnoughUp(Match& m, uint32_t on_ball, bool false_full_back, const Numbers& n) {
  const int level = m.AttackLevel();
  if (level == 0) return false;
  if (level == 1) return !(m.ThePitch().box_line - n.short_of_the_box > m.Up(on_ball));
  if (level != 2 && level != 3) return true;
  if (level == 2 && 0.0f > m.Up(on_ball)) return false;
  const float limit = m.TheirLineUp() - n.short_of_their_line, at = m.Up(on_ball);
  const bool excused = level == 2 ? !false_full_back : m.CarrierGrade() < n.urged_grade && !false_full_back;
  return !(limit > at && (excused || n.short_of_their_line > at));
}

bool IsTooFarAcross(Match& m, uint32_t man, uint32_t on_ball, bool freed, bool false_full_back, const Numbers& n) {
  const float apart = std::fabs(m.Across(man) - m.Across(on_ball)) - n.apart_slack;
  const float widest = false_full_back ? n.widest_false_full_back : freed ? n.widest_freed : n.widest;
  return apart > widest;
}
bool IsInsideTheWidthOfTheBox(Match& m, uint32_t man) { return m.ThePitch().box_half_width > std::fabs(m.Across(man)); }

bool CounterStateForbids(Match& m, uint32_t man) {
  return m.IsDefensiveFullBack(man) ? m.CounterState() != 2 : m.CounterState() == 0;
}

// Two mates already where he would go: on his side of the pitch, level with him or ahead.
bool AMateIsAlreadyThere(Match& m, uint32_t man, uint32_t on_ball, float across, bool false_full_back, const Numbers& n) {
  for (int k = 0; k < int(kTeamSize); ++k) {
    const uint32_t mate = uint32_t((m.Side() != 0 ? kTeamSize : 0) + k);
    if (mate == man || mate >= kPlayers || !m.IsOnThePitch(mate)) continue;
    const float his_across = m.Across(mate);
    if (0.0f > SideOfPitch(across) * SideOfPitch(his_across)) continue;
    if (n.behind_counts > m.Up(mate) - m.Up(man)) continue;
    float slack = mate == on_ball ? n.carrier_across : n.mate_across;
    if (m.IsFullBackFinisher(man)) slack = 0.0f;
    const float his = m.Up(man), mates = m.Up(mate);
    if (false_full_back) {
      if (mates >= his && n.false_full_back_beside > std::fabs(his_across - m.Across(man))) return true;
    } else if (mates >= his && std::fabs(his_across) > m.ThePitch().half_width - slack && SideOfPitch(m.Across(man)) == SideOfPitch(his_across)) {
      return true;
    }
  }
  return false;
}

bool TwoOpponentsAreGoalSide(Match& m, uint32_t man, const Numbers& n) {
  const int them = m.Side() == 0;
  int found = 0;
  for (int k = 0; k < int(kTeamSize); ++k) {
    const uint32_t other = uint32_t(them * kTeamSize + k);
    if (other >= kPlayers || m.Up(man) > m.Up(other)) continue;
    const float z = m.Across(man), his = m.Across(other);
    if (SideOfPitch(z) == SideOfPitch(his) && std::fabs(his) > std::fabs(z) && ++found >= n.opponents_goal_side) return true;
  }
  return false;
}

// --- must he stop ---

// A pass on its way to him keeps him going a third of a second; any other such event ends the run.
bool IsTheEventOurs(Match& m, uint32_t man, bool& stops) {
  if (!m.EventIsAKickToHim(man)) return false;
  stops = !m.EventWasAPass() || m.SinceEvent() >= m.Fps() / 3;
  return true;
}
bool HasSlowedToNothing(Match& m, uint32_t man, const Numbers& n) {
  return m.HasTimeOnTheBall(man, 0.0f) && m.MarkingKind(man) <= n.slowed_marking_kind && m.PerTick(n.slowed) > Length(m.Velocity(man));
}
bool IsPastTheLines(Match& m, uint32_t man, const Numbers& n) {
  return m.Up(man) > m.TheirLineUp() + n.past_their_line || 0.0f > m.ThePitch().goal_area_line - m.Up(man);
}
bool IsUrgedOn(Match& m, uint32_t man, bool overlapping, const Numbers& n) {
  const uint32_t number = NumberOf(man);
  bool urged = false;
  if (overlapping && m.NoteWaits(number) != 0) urged = m.HasAConcept(number);
  if (m.IsOrdered(kWingRotation, kWholeSide)) urged = true;
  if (m.CarrierGrade() >= n.urged_grade) urged = true;
  return urged;
}
// Some time into it, with the man on the ball out on the other side of the pitch.
bool TheBallIsOnTheOtherSide(Match& m, uint32_t man, uint32_t on_ball, const Numbers& n) {
  const float z = m.Across(on_ball);
  return SideOfPitch(z) != SideOfPitch(m.Across(man)) && std::fabs(z) > m.ThePitch().half_width * n.far_side;
}
bool IsTooFarAheadOfTheBall(Match& m, uint32_t man, uint32_t on_ball, const Numbers& n) {
  return m.Up(man) - m.Up(on_ball) > n.ahead_of_the_ball;
}
// He is not the team's overlapper: only with the full backs told to attack, and with the man on the ball not looking away.
bool MayNotGoWithoutBeingNamed(Match& m, uint32_t man, uint32_t on_ball, const Numbers& n) {
  if (!m.IsOrdered(kAttackingFullBacks, kWholeSide)) return true;
  return SideOfPitch(m.Across(on_ball)) != SideOfPitch(m.Across(man)) &&
         m.AngleBetween(m.Facing(on_ball), m.BearingBetween(on_ball, man)) > n.looks_elsewhere;
}
// The man on the ball makes straight for their goal, and both are at the box already.
bool TheManOnTheBallDrivesAtTheBox(Match& m, uint32_t man, uint32_t on_ball, const Numbers& n) {
  if (!(n.drives_on > m.OffOurAttack(on_ball) && RunsFasterThan(m, on_ball, n.drives_at))) return false;
  const float box = m.ThePitch().box_line;
  return m.Up(on_ball) > box && m.Up(man) > box;
}
bool TheManOnTheBallRunsPastHim(Match& m, uint32_t man, uint32_t on_ball, const Numbers& n) {
  return std::fabs(m.Across(man)) > m.ThePitch().half_width && m.Up(on_ball) > m.Up(man) && RunsFasterThan(m, on_ball, n.drives_at);
}
bool AMateIsWhereHeGoes(Match& m, uint32_t man, uint32_t on_ball, const Numbers& n) {
  const bool false_full_back = m.IsTheFalseFullBack(man);
  for (int k = 0; k < int(kTeamSize); ++k) {
    const uint32_t mate = uint32_t(m.Side() * kTeamSize + k);
    if (mate == man || mate >= kPlayers || !m.IsOnThePitch(mate)) continue;
    float slack = mate == on_ball ? n.stop_slack_carrier : n.stop_slack;
    if (m.IsOffensiveFullBack(man)) slack = n.stop_slack_offensive;
    else if (m.IsFullBackFinisher(man)) slack = 0.0f;
    const float his = m.Up(man), mates = m.Up(mate), mz = m.Across(mate), hz = m.Across(man);
    if (false_full_back) {
      if (mates >= his && n.stop_slack_false_full_back > std::fabs(mz - hz)) return true;
    } else if (mates > his && std::fabs(mz) > m.ThePitch().half_width - slack && SideOfPitch(hz) == SideOfPitch(mz)) {
      return true;
    }
  }
  return false;
}

// --- the choice ---

bool TurnedTheRightWay(Match& m, uint32_t man, uint32_t on_ball, bool at_a_throw, const Numbers& n) {
  if (m.Carrier() >= kPlayers) return true;
  const float facing = m.Facing(on_ball), to_him = m.BearingBetween(on_ball, man);
  if (!(std::fabs(m.Across(man)) > std::fabs(m.Across(on_ball)))) return true;
  float most = at_a_throw ? n.behind_at_a_throw : n.behind_the_ball;
  if (m.IsOffensiveFullBack(man)) most = n.behind_offensive;
  float off = (0.0f > to_him ? to_him + 360.0f : to_him >= 360.0f ? to_him - 360.0f : to_him) - facing;
  if (std::fabs(off) > 180.0f) off -= (0.0f > off ? -1.0f : 1.0f) * 360.0f;
  return !(std::fabs(off) > most);
}

bool IsCloseWithHisBackTurned(Match& m, uint32_t man, uint32_t on_ball, const Numbers& n) {
  const float dx = m.Up(on_ball) - m.Up(man), dz = m.Across(on_ball) - m.Across(man);
  return n.close * n.close > dz * dz + dx * dx && m.AngleBetween(m.Facing(man), m.AttackHeading()) > n.turned_back_close;
}

}  // namespace

bool FitToSetOff(Match& m, uint32_t man, uint32_t on_ball, bool freed, const Numbers& n) {
  if (on_ball == man || on_ball >= kPlayers || !MayTakePartAtAll(m, man)) return false;
  if (!PlaysOnAFlank(m.RoleOf(man)) || m.CounterKeepsHimBack()) return false;
  const bool false_full_back = m.IsTheFalseFullBack(man);
  if (!ManOnTheBallIsFarEnoughUp(m, on_ball, false_full_back, n)) return false;
  if (!freed && !m.IsRobertoCarlos(man) && m.Up(man) > m.Up(on_ball)) return false;
  if (!m.IsTheOverlapper(man)) return false;
  if (IsTooFarAcross(m, man, on_ball, freed, false_full_back, n) || IsInsideTheWidthOfTheBox(m, man) || m.IsCrowdedOut(man)) return false;
  const float z = m.Across(man), carriers = m.Across(on_ball);
  float across = z;  // the side of the pitch the overlap is on
  if (std::fabs(carriers) > std::fabs(z)) {
    if (n.alongside > std::fabs(m.Up(man) - m.Up(on_ball))) return false;
    across = (carriers + z) * 0.5f;
  }
  if (CounterStateForbids(m, man)) return false;
  if (freed || m.IsRobertoCarlos(man)) return true;
  m.LookForACarrier();
  if (AMateIsAlreadyThere(m, man, on_ball, across, false_full_back, n)) return false;
  return m.IsOrdered(kFalseFullBacks, kWholeSide) || !TwoOpponentsAreGoalSide(m, man, n);
}

bool CanBeUsed(Match& m, uint32_t man, uint32_t on_ball, const Numbers& n) {
  if (on_ball >= kPlayers) return false;
  const float carriers = std::fabs(m.Across(on_ball));
  if (!(carriers > std::fabs(m.Across(man))) || !(carriers > m.ThePitch().goal_area_half_width)) return true;
  const float z = m.Across(on_ball), x = m.Up(on_ball), facing = m.Facing(on_ball);
  const float way = !(0.0f == z && x == x) ? m.Atan2(0.0f, 0.0f - z) : 0.0f;  // straight back to the middle
  return !(std::fabs(m.Turn(facing, way)) > n.turned_to_the_line);
}

bool ByTheCornerOfTheBox(Match& m, uint32_t man, const Numbers& n) {
  const Pitch pitch = m.ThePitch();
  if (pitch.box_line - n.before_the_box > m.Up(man)) return false;
  if (pitch.goal_area_half_width + n.wide_of_goal_area > std::fabs(m.Across(man))) return false;
  if (pitch.goal_area_line - n.ball_short_of_goal_area > m.BallUp()) return false;
  if (pitch.goal_area_half_width > std::fabs(m.BallAcross())) return false;
  return m.IsPastTheBall(man, n.past_the_ball);
}

bool FarPostIsTaken(Match& m, uint32_t man) {
  for (int rank = 0; rank < int(kTeamSize); ++rank) {
    const uint32_t mate = m.MateNearby(man, rank);
    if (mate >= kPlayers || mate == man || !m.MayBeOnARun(m.Order(mate % kTeamSize))) continue;
    const float to = m.MakingForAcross(man);
    if (SideOfPitch(to) == SideOfPitch(m.Across(man)) && std::fabs(to) > m.ThePitch().goal_area_half_width) return true;
  }
  return false;
}

bool MustStop(Match& m, uint32_t man, const Numbers& n) {
  if (!m.SwitchedOn() || (!m.InPlay() && !m.IsAThrowIn()) || !m.WeHaveTheBall()) return true;
  if (m.IsOrdered(kDefensive, man)) return false;  // he never set off of his own: the coach's order does not end it either
  if (m.IsTakingAPass(man) || m.IsDown(man)) return true;
  if (m.IsBeingPassedTo(man)) return false;
  bool stops = false;
  if (IsTheEventOurs(m, man, stops)) return stops;
  if (HasSlowedToNothing(m, man, n) || ByTheCornerOfTheBox(m, man, n) || IsPastTheLines(m, man, n)) return true;

  const uint32_t on_ball = m.OurPasser();
  if (on_ball >= kPlayers) return false;
  const uint32_t number = NumberOf(man);
  const bool overlapping = m.Order(number) == kOverlapOrder  /* a man PES cannot name reads as the first */;
  const bool urged = IsUrgedOn(m, man, overlapping, n);
  if (overlapping && m.NoteTimed(number) != 0) {
    if (uint32_t(m.RunAge(man)) > uint32_t(m.Fps() * n.long_in) && TheBallIsOnTheOtherSide(m, man, on_ball, n)) return true;
  } else {
    if (IsTooFarAheadOfTheBall(m, man, on_ball, n)) return true;
    if (!urged && !m.IsTheOverlapper(man) && MayNotGoWithoutBeingNamed(m, man, on_ball, n)) return true;
    if (TheManOnTheBallDrivesAtTheBox(m, man, on_ball, n) || TheManOnTheBallRunsPastHim(m, man, on_ball, n)) return true;
  }
  if (FarPostIsTaken(m, man) && !urged && overlapping && m.IsHeldBack(man)) return true;
  m.LookForACarrier();
  return AMateIsWhereHeGoes(m, man, on_ball, n);
}

bool NobodyGoes(Match& m, uint32_t on_ball, bool at_a_throw, int limit, const Numbers& n) {
  int under_way = 0;
  for (int man = 0; man < int(kTeamSize); ++man)
    if (m.Order(man) == kOverlapOrder && limit <= int(uint8_t(++under_way))) return true;
  if (m.EventWasThisKind(kEventKind3, kDetailNobody)) return true;
  if (m.IsPastTheBoxLine(on_ball)) return true;
  if (limit <= 1 && m.AnotherRunHasTheFlank()) return true;
  return !at_a_throw && m.MarkingKind(on_ball) == kMarkingThatTurnsHim && n.facing_back > m.FacingOffItsBearing(on_ball);
}

int WhoGoes(Match& m, uint32_t on_ball, bool at_a_throw, const Numbers& n) {
  const int flank = m.TeamLane();
  for (int number = 0; number < int(kTeamSize); ++number) {
    const uint32_t man = uint32_t(m.Side() * kTeamSize + number);
    if (!m.IsFreeFor(number, man)) continue;
    if (m.OrderNow(number) == kActionThrow && m.EventWasThisKind(kEventKind3, kDetailNotTheThrower)) continue;
    if (m.IsInPassSupport(number)) continue;
    if (flank != 3 && flank != 0 && m.Lane(man) == flank) continue;
    if (!FitToSetOff(m, man, on_ball, false, n) || !m.IsTheOverlapper(man)) continue;
    if (!TurnedTheRightWay(m, man, on_ball, at_a_throw, n) || !CanBeUsed(m, man, on_ball, n)) continue;
    if (IsCloseWithHisBackTurned(m, man, on_ball, n) || MustStop(m, man, n)) continue;
    return number;  // one at a time
  }
  return -1;
}

bool GoesInside(Match& m, uint32_t man, uint32_t on_ball, const Numbers& n) {
  const float carriers = std::fabs(m.Across(on_ball));
  if (!(carriers > m.ThePitch().half_width - n.by_the_touchline && carriers > std::fabs(m.Across(man)))) return false;
  for (int k = 0; k < int(kTeamSize); ++k) {
    const uint32_t other = uint32_t((m.Side() == 0) * kTeamSize + k);
    if (other >= kPlayers) continue;
    if (n.in_the_way > std::fabs(m.Turn(m.ForwardBearingOf(on_ball), m.BearingBetween(on_ball, other))) &&
        n.in_the_way_within > m.DistanceBetween(on_ball, other))
      return true;
  }
  return false;
}

// Out of the team's lane only the tests of MustStop; in it, with nothing holding him, also whether he may still take part, has time and still runs.
bool Stops(Match& m, uint32_t man, const Numbers& n) {
  const int flank = m.TeamLane(), lane = m.Lane(man), before = m.LaneBefore(man);
  if ((lane == flank || before == flank) && m.HasAFreeConcept(NumberOf(man))) {
    if (!m.MayStillTakePart(man) || !m.HasTimeOnTheBall(man, n.shadow)) return true;
    const float speed = Length(m.Velocity(man));
    if (m.PerTick(n.jog) * n.jog_share > speed) return true;
  }
  return MustStop(m, man, n);
}

}  // namespace pes::overlap_run
