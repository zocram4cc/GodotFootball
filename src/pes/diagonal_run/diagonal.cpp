#include "diagonal.hpp"

#include <cmath>

namespace pes::diagonal_run {
namespace {

constexpr int kHolding = 0x1E, kAfterwards = 1;                 // orders (OPEN what 0x1E is)
constexpr int kRunningFlag = 21, kTurningFlag = 32;              // bits of a motion's flags (OPEN)
constexpr float kDegreesPerRadian = 57.29578f, kTwoPi = 6.2831855f;
constexpr uint32_t kEverybody = 0xFFFFFFFF;
constexpr int kRunningJob = 0x30, kDefenderRoles = 3, kClassicNo10 = 8, kAnchorMan = 11, kPlayMaker = 13;
constexpr int kRightFooted = 0, kLeftFooted = 1;
constexpr int kOutletRoles = (1 << 3) | (1 << 4) | (1 << 6) | (1 << 9), kHighestRole = 9;

uint32_t NumberOf(uint32_t man) { return man < kPlayers ? man % kTeamSize : 0; }

uint32_t Ticks(Match& m, float seconds) { return uint32_t(int64_t(m.FpsAsFloat() * seconds + 0.5f)); }

float Sign(float x) { return 0.0f > x ? -1.0f : 1.0f; }

// The men of the side by the analysis' measure, less a bonus for those on the middle's side of the ball.
Ranking MenInsideFirst(Match& m, const Numbers& n) {
  Ranking list{};
  for (auto& side : list.men)
    for (Entry& e : side) e.player = 255;
  for (uint8_t& r : list.rank) r = 10;
  for (int nth = 0; nth < int(kTeamSize); ++nth) {
    const uint32_t man = m.InOrderOfRank(nth);
    if (man >= kPlayers) break;
    float value = m.MeasureOf(man);
    const float ball = m.BallAcross();
    if (Sign(m.Across(man) - ball) == Sign(0.0f - ball)) value -= n.inside_bonus;
    const int side = man >= kTeamSize;
    list.men[side][list.count[side]] = {man, value};
    ++list.count[side];
  }
  m.Sort(list);
  return list;
}

bool OrderAllows(Match& m, int order, uint32_t number, uint32_t player) {
  if (m.OrderGroup(order) < 2) return false;
  if (order == kAfterwards) return !m.HoldsBack(number);
  if (order == kHolding) {  // not for some classes of position
    if (m.PositionClass(player) == 5 || m.PositionClass(player) == 25 || m.PositionClass(player) == 21) return false;
  }
  return true;
}

// A marked man who has been a while in his order and is closely tracked starts only from next to standing.
bool MarkedButSettled(Match& m, uint32_t player, uint32_t number, const Numbers& n) {
  const uint32_t age = uint32_t(m.RunAge(number));
  if (age <= Ticks(m, n.marked_from) || age >= Ticks(m, n.marked_to) || m.Tracked(player) < n.tracked_least) return true;
  return !(m.Speed(player) > m.PerTick(n.still_up_to));
}

// A man of the class that holds (0x1E): he needs the place in front of him to be near enough and an opponent that way.
bool HasRoomTowardsHisPlace(Match& m, uint32_t player, const Numbers& n) {
  const int position = m.PositionClass(player);
  if (((position - 2) & 0xEE) == 0 && position != 18) return true;  // 2, 3 and 19 are not asked
  Vec3 place{};
  m.PlaceToAimAt(player, place);
  if (m.FarnessOfPlace(player, place) > n.point_far) return false;
  const Vec3 him = m.Place(player);
  float bearing = 0.0f;
  if (!(place.z == him.z && place.x == him.x)) {
    bearing = m.ArcTangent(place.x - him.x, place.z - him.z);
    if (0.0f > bearing) bearing += kTwoPi;
    bearing *= kDegreesPerRadian;
  }
  return m.OpponentInCone(player, bearing, n.room_cone, n.room_reach);
}

bool MayRunBehind(Match& m, uint32_t player, uint32_t number, int order, const Numbers& n) {
  const bool takes_part = m.MayStillTakePart(player);
  const bool named = m.IsNamed(number);
  const bool ready = IsFitToBreakAway(m, player, n);
  if (!named && !takes_part && !ready) return false;
  if (m.MotionFlag(player, kRunningFlag)) return false;
  if (!m.MayRunBehind(player) && !m.IsUrgedOn()) return false;
  if (!ready) {
    if (takes_part) {
      if (!MarkedButSettled(m, player, number, n)) return false;
      if (m.MotionFlag(player, kTurningFlag)) return false;
    }
    if (!named && m.SinceLast(player, kDiagonalOrder) < Ticks(m, n.again)) return false;
  }
  if (m.SinceLast(player, kOtherOrder) < Ticks(m, n.after_other)) return false;
  if (m.MarkerOf(player) >= kPlayers || m.IsBusy(player) || m.HasTimeOnTheBall(player)) return false;
  if (takes_part && std::fabs(m.BallAcross()) > m.PitchGoalAreaHalfWidth() + n.wide_beyond) return false;
  if (order == kHolding && !HasRoomTowardsHisPlace(m, player, n)) return false;
  return m.PassLooksOn(player);
}

// The man on the ball carries it our way at a good pace, looking where he goes, with no kick under way.
bool IsMovingForUs(Match& m, uint32_t on_ball, const Numbers& n) {
  const float least = m.RunSettings().least_speed;
  const Vec3 going = m.VelocityToo(on_ball);
  const float course = m.BearingOf(going);
  if (m.AngleBetween(m.AttackHeading(), course) > n.moving_turned) return false;
  const float soon = m.BallUpIn(n.look_ahead);
  if (0.0f > soon && m.UpOfTheLine() > soon) return false;
  m.IsUrgedOn();
  if (least > m.ToKmh(std::sqrt(going.y * going.y + going.x * going.x + going.z * going.z))) return false;
  float facing = m.BodyBearing(on_ball);
  if (0.0f > facing) facing += 360.0f;
  else if (!(facing < 360.0f)) facing += -360.0f;
  float off = facing - course;
  if (std::fabs(off) > 180.0f) off -= (0.0f > off ? -1.0f : 1.0f) * 360.0f;
  if (std::fabs(off) > n.facing_off_course) return false;
  return !m.IsKicking(on_ball);
}

bool IsTurnedFromHim(Match& m, uint32_t on_ball, uint32_t player, const Numbers& n) {
  return on_ball >= kPlayers || std::fabs(m.Turn(m.Facing(on_ball), m.Bearing(on_ball, player))) > n.pass_looks;
}

// May the man be offered at all: his order, the job the team gives him, how deep a defender is, and his styles.
bool MayRunDiagonally(Match& m, uint32_t player, const Numbers& n) {
  const uint32_t number = NumberOf(player);
  if (m.RoleOf(number) == 0) return false;
  const int order = m.Order(number);
  if ((order == kOtherOrder || !m.IsFree(uint32_t(order), player)) && !m.MayAnyway(player)) return false;
  if (order == kDiagonalOrder || m.Job(number) != kRunningJob) return false;
  if (m.RoleOf(number) <= kDefenderRoles && m.TeamsOwnMan() != player && !m.IsLevelWith(player, n.short_of_defenders)) return false;
  return !m.HasStyle(player, kClassicNo10) && !m.HasStyle(player, kAnchorMan) && !m.HasStyle(player, kPlayMaker);
}

// The ring round where the ball will be in which he may stand: wider the further he is from their line.
float RingWidth(const Settings& s, float from_line, float cap, const Numbers& n) {
  const float share = !(n.room_from < from_line) ? 0.0f : from_line >= n.room_to ? 1.0f : (from_line - n.room_from) / (n.room_to - n.room_from);
  return std::fmin((s.ring_most - s.ring_most_urged) * (share * 100.0f) / 100.0f + s.ring_most_urged, cap);
}

}  // namespace

uint32_t ManOnTheBall(Match& m) {
  const uint32_t carrier = m.Carrier();
  const bool urged = m.IsUrgedOn();
  return carrier >= kPlayers && urged ? m.TeamsManForTheBall() : carrier;
}

bool HasNoBallInFront(Match& m, uint32_t player, const Numbers& n) {
  const uint32_t role = uint32_t(m.RoleOf(NumberOf(player)));
  if (role <= uint32_t(kHighestRole) && (kOutletRoles >> role) & 1) return true;
  if (!m.PassesTheRoleGate(player)) return true;
  const float wide = std::fabs(m.Across(player));
  if (std::fabs(m.BallAcross()) > wide || m.PitchGoalAreaHalfWidth() > wide) return true;
  if (!(wide > m.PitchHalfWidth() - n.wide_line_short)) return false;
  return m.BallInHisCone(player, n.ball_cone, n.ball_reach);
}

bool HasTheLane(Match& m, const Numbers& n) {
  if (std::fabs(m.BallAcross()) > m.PitchGoalAreaHalfWidth()) return false;
  if (m.Forward() * m.BallPlace().x > m.PitchBoxLine() - n.lane_short_of_box) return false;
  const uint32_t carrier = m.Carrier();
  if (carrier >= kPlayers) return false;
  const float speed2 = m.SpeedSquared(carrier);
  const float fast = n.lane_fast_m_per_hour / (m.FpsAsFloat() * 3600.0f);
  if (fast * fast > speed2) {
    const float moves = m.PerTickToo(n.lane_moves);
    if (moves * moves > speed2 || m.Tracked(carrier) < n.tracked_least) return false;
  }
  const float to_the_line = m.BallPlace().z > 0.0f ? 180.0f : 0.0f, course = m.Course(carrier);
  if (std::fabs(m.Turn(to_the_line, course)) > n.lane_to_line) return false;
  const float facing = m.Facing(carrier);
  if (std::fabs(m.Turn(to_the_line, facing)) > n.lane_to_line) return false;
  const float heading = m.AttackHeading();
  return !(std::fabs(m.Turn(heading, course)) > n.lane_from_attack) && !(std::fabs(m.Turn(heading, facing)) > n.lane_from_attack);
}

bool IsLevelBesideTheBall(Match& m, uint32_t player, const Numbers& n) {
  const Vec3 him = m.Place(player), ball = m.BallPlace();
  if (std::fabs(him.x - ball.x) > n.beside_along) return false;
  if (n.beside_across > std::fabs(him.z - ball.z)) return false;
  if (m.BallIsBeyond(player, n.beside_ahead)) return false;
  if (std::fabs(him.z - ball.z) > n.beside_wide && m.BallIsBeyond(player, 0.0f)) return false;
  if (m.BallIsBeyond(player, 0.0f)) {
    const float heading = m.AttackHeading(), course = m.Course(player), speed = m.SpeedInAll(player), sprint = m.SprintPerTick(n.sprint);
    if (std::fabs(m.Turn(heading, course)) < n.beside_up_the_pitch && speed > sprint * n.beside_sprint_share) return false;
  }
  const float z = std::fabs(m.Place(player).z);
  return !(z > m.PitchGoalAreaHalfWidth()) || !(z > std::fabs(m.BallPlace().z));
}

bool IsSetElsewhere(Match& m, uint32_t player, const Numbers& n) {
  if (uint32_t(m.Order(NumberOf(player))) > uint32_t(kAfterwards)) return false;
  const float heading = m.AttackHeading();
  if (IsLevelBesideTheBall(m, player, n)) {
    const float course = m.Course(player), speed2 = m.SpeedSquared(player);
    const float least = n.set_speed / (m.FpsAsFloat() * n.set_speed_over);
    if (std::fabs(m.Turn(heading, course)) < n.set_up_the_pitch && std::sqrt(speed2) > least) return true;
    const uint32_t on_ball = ManOnTheBall(m);
    if (on_ball < kPlayers && std::fabs(m.Turn(m.Course(on_ball), heading)) > n.set_back) {
      const Vec3 him = m.Place(player), ball = m.BallPlace();
      const float dx = std::fabs(him.x - ball.x), dz = std::fabs(him.z - ball.z);
      if (dx < n.set_by_along && dz > n.set_by_least && dz < n.set_by_across) return true;
    }
  }
  const Vec3 him = m.Place(player), ball = m.BallPlace();
  const float dx = him.x - ball.x, dz = him.z - ball.z;
  if (n.set_off_the_ball > dz * dz + dx * dx) return false;
  if (!m.IsUnderWay(player) || n.set_left > m.LeftToGo(player) || m.Tracked(player) < n.set_tracked) return false;
  const float going = m.BearingFrom(m.Place(player), m.GoingTo(player));
  if (std::fabs(m.Turn(going, heading)) > n.set_going) return false;
  if (std::fabs(m.Turn(going, m.BearingFrom(m.Place(player), m.BallPlace()))) < n.set_past_ball) return false;
  return !m.OpponentInConeClose(player, going, n.set_cone, n.set_reach);
}

float RunSide(Match& m, uint32_t player, const Settings& s, const Numbers& n) {
  const float forward = m.Forward();
  uint32_t on_ball = m.Carrier();
  if (on_ball >= kPlayers) on_ball = m.ManByTheAnalysis();
  if (on_ball >= kPlayers) on_ball = m.TeamsManForTheBall();
  if (on_ball >= kPlayers) return 0.0f;
  if (m.MustRunRegardless()) {
    const float z = m.Across(player);
    if (std::fabs(z) > m.PitchGoalAreaHalfWidth()) return 0.0f > z ? -forward : forward;
    for (int nth = 0; nth < int(kTeamSize); ++nth) {
      const uint32_t mate = m.MateInHisList(player, nth);
      if (mate >= kPlayers || !m.MayTakePart(mate, 1, 1)) continue;
      return 0.0f <= m.Across(player) - m.Across(mate) ? -forward : forward;
    }
    const float apart = m.Across(player) - m.Across(on_ball);
    if (std::fabs(apart) > s.across_of_him * 0.5f) return 0.0f <= apart ? -forward : forward;
    return 0.0f <= apart ? forward : -forward;
  }
  const Vec3 him = m.Place(on_ball), going = m.GoingTo(on_ball);
  float bearing = m.BearingFrom(him, going);
  const float box = m.PitchBoxLine();
  bool deep_and_wide = false;
  if (m.IsUrgedOn() && std::fabs(m.Across(on_ball)) > n.side_wide)
    deep_and_wide = forward * m.Place(on_ball).x > box - n.side_deep;
  if (deep_and_wide) {
    bearing = m.BearingOffTheMan(on_ball);
  } else if (m.ByItsMotion(on_ball) && m.Carrier() < kPlayers) {
    bearing = m.BearingFrom(m.Place(on_ball), going);
  } else {
    bearing = m.BearingTable(on_ball) + 180.0f;
    if (0.0f > bearing) bearing += 360.0f;
    else if (!(bearing < 360.0f)) bearing += -360.0f;
  }
  float side = (0.0f > m.Turn(m.AttackHeading(), bearing) ? -1.0f : 1.0f) * -1.0f;
  m.AdjustSide(player, side);
  return side;
}

float Worth(Match& m, uint32_t player, uint8_t& how, const Numbers& n) {
  if (player >= kPlayers || !m.IsOnThePitch(player) || m.IsTheReference(player) || m.IsDown(player) || !MayRunDiagonally(m, player, n))
    return 0.0f;
  const uint32_t number = NumberOf(player);
  const bool marked = IsLevelBesideTheBall(m, player, n);
  const float ahead = m.Forward() * (m.Place(player).x - m.BallPlace().x);
  if ((marked ? n.ahead_least_marked : n.ahead_least) > ahead) return 0.0f;
  if (m.Up(player) > m.PitchOuterLine() - n.end_short) return 0.0f;
  const Settings& first = m.RunSettings();
  const float from_line = m.UpOfTheirLine() - m.Up(player);
  if (first.line_least > from_line || !m.StylesAllowRuns()) return 0.0f;
  const Settings& s = m.RunSettings();
  float angle_most = s.angle_most, ring_cap = s.ring_most, ahead_most = s.ahead_most;
  if (m.IsToldTo(player, kDiagonalOrder)) {
    angle_most = s.angle_most_urged, ring_cap = s.ring_most_urged, ahead_most = s.ahead_most_told;
  } else if (m.IsUrgedOn()) {
    angle_most = s.angle_most_urged, ring_cap = s.ring_most_urged, ahead_most = n.line_least_urged;
  }
  if (ahead > ahead_most) return 0.0f;

  const float heading = m.AttackHeading(), course = m.BallCourse(), off_passer = m.BearingOffThePasser();
  if (n.touchline_near > m.PitchHalfWidth() - std::fabs(m.Across(player))) {  // by the touchline: the ball must be turning back in
    const float side = 0.0f > m.Turn(heading, off_passer) ? -1.0f : 1.0f;
    if (!(0.0f > m.Turn(heading, course) * side)) return 0.0f;
  }
  const Vec3 ball = m.BallPlaceIn(n.soon), him = m.Place(player);
  const float dz = ball.z - him.z, dx = ball.x - him.x, distance2 = dz * dz + dx * dx;
  const float width = RingWidth(first, from_line, ring_cap, n);
  const bool fit = IsFitToBreakAway(m, player, n);
  if (fit) {
    if (std::fabs(him.z - ball.z) > n.apart_when_fit) return 0.0f;
  } else {
    const float outer = first.ring_least + width;
    if (distance2 > outer * outer || first.ring_least * first.ring_least > distance2) return 0.0f;
  }
  if (std::fabs(m.AngleFromPlace(course, -first.turn, player)) > angle_most) return 0.0f;
  if (IsSetElsewhere(m, player, n) || m.IsShutOut(player)) return 0.0f;
  if (!fit && !HasNoBallInFront(m, player, n)) return 0.0f;
  if (m.AskBeforeSheet(player, n.asked) && std::fabs(m.SheetAcross(number) - him.z) > n.carrier_sheet) return 0.0f;
  if (!m.HasTheLine(player) || !HasTheLane(m, n)) return 0.0f;
  const Vec3 to = m.PlaceHeRunsTo(player, RunSide(m, player, first, n));
  if (m.IsTakenAlready(player, to)) return 0.0f;
  if (n.close_to_ball > distance2) {
    const float ball_z = m.BallPlace().z;
    if ((0.0f > ball_z - him.z) == (0.0f > to.z - him.z) && !m.BallInConeTo(player, n.beaten_cone, n.beaten_reach) &&
        !m.PasserHasRoom(n.beaten_cone, n.beaten_reach))
      return 0.0f;
  }
  if (!m.IsWorthTheEnd(player)) return 0.0f;
  how = !fit && marked ? 1 : 0;
  return from_line;
}

bool MustEnd(Match& m, uint32_t player, const Numbers& n) {
  const uint32_t number = NumberOf(player);
  if (m.IsDown(player) || m.IsTakenUp(player)) return true;
  if (std::fabs(m.Place(player).x - m.BallPlace().x) > n.ball_along) return true;
  if (m.AskBeforeSheet(player, n.asked) && std::fabs(m.SheetAcross(number) - m.Across(player)) > n.sheet_leave) return true;
  if (m.IsLevelWith(player, m.Up(player) > m.PitchOuterLine() ? n.past_margin : 0.0f)) return true;

  const uint32_t on_ball = ManOnTheBall(m);
  const Vec3 ball = m.BallPlace(), him = m.Place(player);
  const float dz = ball.z - him.z, dx = ball.x - him.x, distance2 = dz * dz + dx * dx;
  if (distance2 > n.other_side_from && m.IsLevelWith(player, n.other_side_margin) && Sign(ball.z - him.z) != Sign(m.GoingAcross(player) - him.z) &&
      IsTurnedFromHim(m, on_ball, player, n))
    return true;

  const float heading = m.AttackHeading();
  if (m.NoteOfHisRun(number) == 2) {
    if (distance2 > n.marked_far || on_ball >= kPlayers) return true;
    if (std::fabs(m.Turn(m.Facing(on_ball), heading)) > n.marked_turned) return true;
    if (m.IsBeyondTheBall(player, n.marked_ahead)) return true;
  } else if (distance2 > n.near_ball && uint32_t(m.RunAge(number)) > Ticks(m, n.under_way)) {
    if (!m.IsLevelWith(player, n.under_way_margin)) return true;
    const float sprint = m.SprintPerTick(n.sprint);
    if (sprint * n.sprint_share > m.SpeedInAll(player)) return true;
    if (std::fabs(m.Turn(heading, m.Facing(player))) > n.turned) return true;
    if (IsTurnedFromHim(m, on_ball, player, n)) return true;
  }
  return m.EndsAnyway(player);
}

bool Stops(Match& m, uint32_t player, const Numbers& n) {
  if (!m.InPlay() || !m.WeHaveTheBall() || m.IsTheReference(player)) return true;
  const uint32_t age = uint32_t(m.RunAge(NumberOf(player)));
  if (age < uint32_t(int64_t(m.FpsAsFloat() * n.lasts + 0.5f))) return false;
  return MustEnd(m, player, n);
}

bool IsFitToBreakAway(Match& m, uint32_t player, const Numbers& n) {
  if (!m.IsUrgedOn()) return false;
  const uint32_t carrier = ManOnTheBall(m);
  const float ball = m.BallAcross();
  if (std::fabs(ball) > m.PitchGoalAreaHalfWidth() && m.BallUp() > m.PitchBoxLine() - n.deep_margin) {
    // Wide and deep: not if his strong foot is the outer one.
    const int foot = m.StrongFoot(carrier);
    if (m.Forward() * ball <= 0.0f ? foot == kLeftFooted : foot == kRightFooted) return false;
  }
  const float wide = m.Across(carrier);
  if (Sign(0.0f - wide) != Sign(m.Across(player) - wide)) return false;
  return !(std::fabs(m.Turn(m.AttackHeading(), m.Facing(carrier))) > n.carrier_looks);
}

bool IsAtAPoint(Match& m, uint32_t player, const Numbers& n) {
  const uint32_t other = m.ManARunToAPointIsOff();
  if (other >= kPlayers) return false;
  if (m.CrowdValue(other) > n.crowd_value) return false;
  if (m.Up(other) > m.Up(player)) return false;
  if (!(m.Up(player) <= m.PitchBoxLine() + n.past_box)) return false;
  const float z = m.Across(player);
  if (std::fabs(z - m.Across(other)) > n.level_across) return false;
  if (std::fabs(z) > n.widest) return false;
  if (std::fabs(m.Up(player) - m.Up(other)) > n.apart_along) return false;
  if (!m.ManInCone(player, other, n.in_front_cone, n.in_front_reach)) return false;
  if (m.DistanceSquared(other, player) > n.near_him) return false;
  if (std::fabs(m.Turn(m.AttackHeading(), m.Facing(other))) > n.him_looks) return false;
  if (m.HasManInHisCone(other, n.his_cone, n.his_reach)) return false;
  if (!m.IsLevelWith(player, n.gone_past)) return false;
  const uint32_t marker = m.MarkerOf(player);
  if (marker >= kPlayers) return false;
  if (m.DistanceSquared(player, marker) > n.marker_near) return false;
  if (!m.AskBeforeSheet(player, n.asked)) return true;
  return !(std::fabs(m.SheetAcross(NumberOf(player)) - z) > n.sheet_across);
}

bool RunToAPoint(Match& m, uint32_t& men, Vec3& point, const Numbers& n) {
  const uint32_t left_out = m.LeftOutOfPoints();
  m.AskBeforePoints();
  for (int nth = 0; nth < int(kTeamSize); ++nth) {
    const uint32_t man = m.InOrderOfRank(nth);
    if (man >= kPlayers) break;
    if (man == left_out) continue;
    const uint32_t number = man % kTeamSize;
    if (!m.IsFree(uint32_t(m.Order(number)), man)) continue;
    if (m.MotionFlag(man, kRunningFlag)) continue;
    if (m.SinceLast(man, kDiagonalOrder) < Ticks(m, n.point_again)) continue;
    if (m.IsBusy(man) || !IsAtAPoint(m, man, n)) continue;
    Vec3 found{};
    if (!m.PointFor(man, found)) continue;
    men |= 1u << number;
    point = found;
    return true;
  }
  return false;
}

bool RunBehindTheMarker(Match& m, uint32_t& men, const Numbers& n) {
  const uint32_t carrier = ManOnTheBall(m);
  if (carrier >= kPlayers) return false;
  const Ranking list = MenInsideFirst(m, n);
  for (int nth = 0; nth < int(kTeamSize); ++nth) {
    const uint32_t man = list.men[m.Side()][nth].player;
    if (man >= kPlayers) break;
    if (man == carrier) continue;
    const uint32_t number = man % kTeamSize;
    const int order = m.Order(number);
    if (order == kDiagonalOrder || !OrderAllows(m, order, number, man) || !MayRunBehind(m, man, number, order, n)) continue;
    men |= 1u << number;
    return true;
  }
  return false;
}

Chosen WhoMay(Match& m, Vec3& point, const Numbers& n) {
  Chosen chosen{0, Kind::kAnybody};
  if (!m.RunIsSwitchedOn() || !m.InPlay() || !m.WeHaveTheBall()) return chosen;
  if (RunToAPoint(m, chosen.men, point, n)) return {chosen.men, Kind::kToAPoint};
  const uint32_t on_ball = ManOnTheBall(m);
  if (on_ball >= kPlayers || m.Motion(on_ball) == n.motion_stopping) return chosen;
  if (std::fabs(m.Turn(m.AttackHeading(), m.Facing(on_ball))) > n.man_turned_away) return chosen;
  if (RunBehindTheMarker(m, chosen.men, n)) return {chosen.men, Kind::kBehindTheMarker};
  if (m.MustRunRegardless()) {
    if (m.Reference() < kPlayers) chosen.men = kEverybody;
    return chosen;
  }
  if (IsMovingForUs(m, on_ball, n)) chosen.men = kEverybody;
  return chosen;
}

}  // namespace pes::diagonal_run
