// The run itself: when it stops, who may, and what it is worth.
#include "diagonal.hpp"
#include "numbers.hpp"

namespace pes::diagonal_run {

using N = Numbers;

namespace {
int64_t Frames(Match& m, float seconds) { return int64_t(m.FramesPerSecond() * seconds + 0.5f); }
}  // namespace

bool Stops(Match& m, uint32_t man) {
  Inside in(m, Rule::kStops);
  if (m.PlayingRules() != N::kPlayingRules) return true;
  if (!m.Flag255(m.Side())) return true;
  if (m.Reference() == man) return true;  // the ball is his, or the team plays around him
  if (m.FramesInAction(m.Side(), SlotOf(man)) < uint64_t(Frames(m, N::kStopNoEarlier_s))) return false;
  return Over(m, man);
}

bool Over(Match& m, uint32_t man) {
  Inside in(m, Rule::kOver);
  const int group = GroupOf(int(man));
  const int slot = SlotOf(man);
  if (m.Barred(man)) return true;
  if (m.SpecialData(man)) return true;
  const Vec3 body = m.Body(man);
  const Vec3 ball = m.BallPlace();
  if (std::fabs(body.x - ball.x) > N::kFarInX) return true;
  if (m.ByTeamOrder(group, man) && std::fabs(m.PlaceOf(group, slot).z - body.z) > N::kAwayFromHisPlace) return true;
  const float onward = float(int8_t(m.Direction(group))) * body.x;
  if (m.Beyond(man, onward > m.ThePitch().half_length ? N::kHalfwayMargin : 0.0f)) return true;
  uint32_t holder = m.ManWithBall();
  const bool has_ball = m.SideHasBall(group);
  if (holder > 21 && has_ball) holder = m.TeamsMan(group);
  const float dz = ball.z - body.z, dx = ball.x - body.x;
  const float away = dz * dz + dx * dx;
  // He is far from the ball, about to be offside, and heading for the other side of the ball than he stands on: over unless the man on the ball
  // can be seen to look his way.
  if (away > N::kNearBallStop && m.Beyond(man, N::kOnsideMargin)) {
    const float to_z = m.TargetZ(man), z = m.Body(man).z;
    const float ball_side = 0.0f > ball.z - z ? -1.0f : 1.0f;
    const float going = 0.0f > to_z - z ? -1.0f : 1.0f;
    if (ball_side != going) {
      if (holder > 21) return true;
      if (std::fabs(m.Turn_deg(m.Facing_deg(holder), m.BearingBetween_deg(holder, man))) > N::kHolderAway) return true;
    }
  }
  const float forward = m.Forward_deg(group);
  const auto turned_away = [&] { return std::fabs(m.Turn_deg(m.Facing_deg(holder), m.BearingBetween_deg(holder, man))) > N::kHolderAway; };
  if (m.NoteKind(group, slot) == 2) {  // OPEN what the note of kind 2 says
    if (away > N::kKind2FarSquared) return true;
    if (holder > 21) return true;
    if (std::fabs(m.Turn_deg(m.Facing_deg(holder), forward)) > N::kKind2Turned) return true;
    if (m.Ahead(m.Body(man).x, m.BallPlace().x, m.Direction(group), N::kBesideMargin)) return true;
  } else if (away > N::kFarSquared && m.FramesInAction(group, slot) > uint32_t(Frames(m, N::kRunLong_s))) {
    if (!m.Beyond(man, N::kLateMargin)) return true;
    const float pace = m.Pace(N::kTopSpeed);
    const Vec3 v = m.VelocityAhead(man);
    if (pace * N::kKeepPace > m.Root(v.y * v.y + v.x * v.x + v.z * v.z)) return true;  // he has slowed
    if (std::fabs(m.Turn_deg(forward, m.Facing_deg(man))) > N::kTurnedBack) return true;
    if (holder > 21) return true;
    if (turned_away()) return true;
  }
  return m.OverAnyway(man);
}

uint32_t Holder(Match& m) {
  Inside in(m, Rule::kHolder);
  const uint32_t man = m.ManWithBall();
  const bool has_ball = m.SideHasBall(m.Side());
  if (man > 21 && has_ball) return m.TeamsMan(m.Side());
  return man;
}

uint32_t Choose(Match& m, Runners& runners) {
  Inside in(m, Rule::kChoose);
  runners.found = 0;
  if (!m.SwitchedOn(N::kSwitch)) return 0;
  if (m.PlayingRules() != N::kPlayingRules) return 0;
  if (!m.Flag255(m.Side())) return 0;
  if (FirstSearch(m, runners, runners.found)) {
    const uint32_t found = runners.found;
    runners.search = N::kOwnSearch;
    return found;
  }
  const uint32_t holder = Holder(m);
  if (holder <= 21) {
    if (m.Position(holder) == 7) return 0;
    const float facing = m.Facing_deg(holder);
    if (std::fabs(m.Turn_deg(m.HandedForward_deg(), facing)) > 120.0f) return 0;
  }
  if (SecondSearch(m, runners.found)) {
    const uint32_t found = runners.found;
    runners.search = N::kByTheBall;
    return found;
  }
  if (m.EverybodyWide(m.Side())) return m.Reference() <= 21 ? 0xFFFFFFFFu : 0u;
  // Nobody was picked, and still all ones for a man on the ball who could be the runner's server: fast enough, going and facing forward.
  const Weights& weights = m.TheWeights();
  const Vec3 v = m.VelocityOnBall(holder);
  const float heading = m.Heading_deg(v);
  if (m.TurnFromHeading_deg(m.Forward_deg(m.Side()), heading) > 115.0f) return 0;
  const Vec3 soon = m.BallPlaceSoon();
  const float direction = float(int8_t(m.Direction(m.Side())));
  const float onward = direction * soon.x;
  if (0.0f > onward && direction * m.Line(m.Side()) > onward) return 0;
  static_cast<void>(m.SideHasBallValue(m.Side()));
  if (weights.no_slower > m.EventSpeed(m.Root(v.y * v.y + v.x * v.x + v.z * v.z))) return 0;
  float facing = m.HeadOfBody_deg(holder);
  facing = 0.0f > facing ? facing + 360.0f : facing >= 360.0f ? facing - 360.0f : facing;
  float off = facing - heading;
  if (std::fabs(off) > 180.0f) off -= (0.0f > off ? -1.0f : 1.0f) * 360.0f;
  if (std::fabs(off) > 75.0f) return 0;
  return m.PositionLeftAlone(m.Position(holder)) ? 0u : 0xFFFFFFFFu;
}

float Worth(Match& m, Runners& runners, uint32_t man) {
  Inside in(m, Rule::kWorth);
  const int slot = SlotOf(man);
  if (runners.found >> slot & 1) {  // one of the searches picked him
    runners.found_by[slot] = runners.search;
    return N::kKeptWorth;
  }
  if (man > 21 || !m.OnThePitch(man)) return 0.0f;
  const uint32_t reference = m.Reference();
  if (reference == man) return 0.0f;
  if (m.Barred(man)) return 0.0f;
  const int side = m.Side();
  if (m.Role(side, slot) == N::kGoalkeeperRole) return 0.0f;

  const uint32_t state = m.StateNow(slot);
  if ((state == N::kPostPlayState || !m.MayTake(state, man)) && !MayLeaveSecondLine(m, man)) return 0.0f;
  if (state == N::kDiagonal) return 0.0f;  // he is on it
  if (m.Concept(side, slot) != N::kNoConcept) return 0.0f;
  if (m.RoleNow(slot) <= N::kDefenderRoles && m.OtherMan() != man && !m.Beyond(man, N::kKeeperRoleMargin)) return 0.0f;
  for (const int what : N::kNotDuring)
    if (m.ThrowLike(man, what)) return 0.0f;

  const Vec3 at = m.Body(man);
  const float forward_x = float(int8_t(m.Direction(side)));
  const Vec3 ball = m.BallPlace();
  const bool beside_ball = ByTheBall(m, man);
  const float least = beside_ball ? N::kBehindBall : N::kAtBall;
  if (least > (at.x - ball.x) * forward_x) return 0.0f;  // behind the ball
  if (at.x * forward_x > m.ThePitch().half_length - N::kGoalLineRoom) return 0.0f;

  const Weights& first = m.TheWeights();
  const int other = OtherSide(side);
  const float depth = (m.LineAt44(other) - at.x) * forward_x;  // short of the other side's line
  if (first.depth_least > depth) return 0.0f;
  if (m.Body5D8(man) == 0) return 0.0f;

  const Weights& weights = m.TheWeights();
  float cone, reach, ahead_of_ball;
  if (m.Listening(man)) {
    cone = weights.cone_called, reach = weights.reach_called, ahead_of_ball = weights.ball_behind_ahead;
  } else if (m.SideHasBallValue(side) > 0) {
    cone = weights.cone_called, reach = weights.reach_called, ahead_of_ball = N::kCalledReach;
  } else {
    cone = weights.cone, reach = weights.reach, ahead_of_ball = weights.ball_behind;
  }
  if ((at.x - ball.x) * forward_x > ahead_of_ball) return 0.0f;

  const float forward = m.Forward_deg(side);
  const float travel = m.BallTravel_deg();
  const float holder_bearing = m.OwnBearing(m.Direction(side), reference);
  if (N::kByTouchLine > m.ThePitch().half_width - std::fabs(at.z)) {  // by the touch line the ball must travel away from his side
    const float one = m.Turn_deg(forward, holder_bearing);
    const float sign = 0.0f > one ? -1.0f : 1.0f;
    if (!(0.0f > m.Turn_deg(forward, travel) * sign)) return 0.0f;
  }

  Vec3 soon = m.BallPlaceSoon();
  const float dz = soon.z - at.z, dx = soon.x - at.x;
  const float away = dz * dz + dx * dx;
  const float share = N::kShallow >= depth ? 0.0f : depth >= N::kDeep ? 1.0f : (depth - N::kShallow) / N::kDepthSpan;
  const float grown = (weights.reach - weights.reach_called) * (share * N::kPercent) / N::kPercent + weights.reach_called;
  const float within = grown < reach ? grown : reach;
  const bool served = CanBeServed(m, man);
  if (served) {
    if (std::fabs(at.z - soon.z) > N::kAlongBall) return 0.0f;
  } else {  // a ring round where the ball is about to be
    const float outer = weights.nearest + within;
    if (away > outer * outer) return 0.0f;
    if (weights.nearest * weights.nearest > away) return 0.0f;
  }

  // He has to stand within the cone behind a point short of the ball, along its travel.
  const auto wrapped = [](float a) { return 0.0f > a ? a + 360.0f : a >= 360.0f ? a - 360.0f : a; };
  const float back = -weights.apex_short;
  m.Move(soon, wrapped(travel), back);
  const float to_him = m.BearingOfPoint(soon, at);
  float off = wrapped(travel) - to_him;
  if (std::fabs(off) > 180.0f) off -= (0.0f > off ? -1.0f : 1.0f) * 360.0f;
  if (std::fabs(off) > cone) return 0.0f;

  if (AlreadyThere(m, man)) return 0.0f;
  if (Crowded(m, man)) return 0.0f;
  if (!served && !InsideOfTheBall(m, man)) return 0.0f;
  if (m.ByTeamOrder(side, man) && std::fabs(m.PlaceOf(side, slot).z - at.z) > N::kPlaceOff) return 0.0f;
  if (!WayOpen(m, man)) return 0.0f;
  if (!CrossComing(m)) return 0.0f;

  const float turn_side = SideToRunTo(m, first, man);
  Vec3 to;
  WhereTo(m, to, first, man, at, turn_side);
  if (m.Unsafe(man, to)) return 0.0f;

  if (N::kShortOfTarget > away) {
    const float towards_ball = 0.0f > ball.z - at.z ? -1.0f : 1.0f;
    const float towards_to = 0.0f > to.z - at.z ? -1.0f : 1.0f;
    if (towards_ball == towards_to && !m.Lane(man, ball, forward, N::kProbe60, N::kProbe75))
      if (!m.Probe(reference, forward, N::kProbe60, N::kProbe75, 0, 1)) return 0.0f;
  }
  if (!Seen(m, man)) return 0.0f;
  runners.found_by[slot] = !served && beside_ball ? 1 : 0;
  return depth;
}

}  // namespace pes::diagonal_run
