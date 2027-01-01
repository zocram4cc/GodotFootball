// The goal, the man on the ball and the opponents about him.
#include <cmath>

#include "rules.hpp"

namespace pes::stop_list {
namespace {

constexpr int kThinkNine = 9, kThinkAtHisPlace = 1;  // of 0x140A580A0, OPEN
constexpr int kKindThatHoldsBack = 1;                // of the orders' kinds, OPEN
constexpr int kBusy = 3;                             // of ThinkGoing: this or more, OPEN

float SignOf(float angle) { return 0.0f > angle ? -1.0f : 1.0f; }

}  // namespace

// No when: less than a second into the run, think state 9, the line from the ball to him more than 22° off his team's way, he more than 0.8 m short
// of the offside line, less than 8.5 m along from the ball, or no opponent within 4 m. Then over when nobody of his side is on the ball or that man
// is kicking; else over when that man faces 40° or more off the line from the ball to him and his motion takes him 40° or more off it too.
bool ManOnTheBallLooksElsewhere(Match& match) {
  constexpr float kAlongHisWay_deg = 22.0f, kOnside_m = -0.8f, kAlong_m = 8.5f, kOpponentNear2 = 16.0f, kTurnedAway_deg = 40.0f;
  const uint32_t man = match.Man();
  const Vec3 at = match.Position(man), ball = match.Ball();
  const float from_ball = WayTo(match, ball, at);
  const float heading = match.Heading();
  if (uint32_t(match.RunAge()) < uint32_t(match.Fps())) return false;
  if (match.ThinkState(man) == kThinkNine) return false;
  if (std::fabs(TurnFromTo(from_ball, heading)) > kAlongHisWay_deg) return false;
  if (!match.IsBeyondOffsideLine(kOnside_m)) return false;
  if (kAlong_m > std::fabs(at.x - ball.x)) return false;
  const Near opponent = match.NearestOfOtherSide();
  if (opponent.player >= kPlayers || opponent.distance2 > kOpponentNear2) return false;
  const uint32_t passer = match.SidesManOnTheBall(match.Side());
  if (passer >= kPlayers || match.IsAKick(match.DoingNow(passer))) return true;
  if (kTurnedAway_deg > std::fabs(TurnFromTo(match.Facing(passer), from_ball))) return false;
  const float going = match.Bearing(match.Position(passer), match.Aim(passer));
  return kTurnedAway_deg <= std::fabs(TurnFromTo(going, from_ball));
}

// No when: more than 3 m short of the offside line; not 14 m ahead of the ball; the line from the ball to him, the way he runs or the next point of
// his way more than 22° off his team's way; no nearest opponent, or one behind him, less than 0.5 m along or more than 2 m across from him, or
// running more than 22° off that way. Then over when the opponent is as fast as he is or faster, or no more than 10 km/h slower.
bool OpponentRunsWithHim(Match& match) {
  constexpr float kOnside_m = -3.0f, kAheadOfTheBall_m = 14.0f, kWithTheWay_deg = 22.0f, kNearTheBall2 = 144.0f;
  constexpr float kAlongBeside_m = 0.5f, kAcrossBeside_m = 2.0f, kAsFast_km_h = 10.0f;
  if (!match.IsBeyondOffsideLine(kOnside_m)) return false;
  const uint32_t man = match.Man();
  const float forward = match.Forward();
  const Vec3 at = match.Position(man), ball = match.Ball();
  if (!IsFarther(forward, ball.x, at.x, kAheadOfTheBall_m)) return false;
  const float from_ball = match.Bearing(ball, at), heading = match.Heading();
  const auto aside = [&](float way) { return std::fabs(TurnFromTo(heading, way)) > kWithTheWay_deg; };
  if (aside(from_ball) || kNearTheBall2 > Apart2(at, ball)) return false;
  if (aside(match.Course(man))) return false;
  if (aside(match.Bearing(at, match.NextPoint(man)))) return false;
  const uint32_t opponent = match.NearestOpponent();
  if (opponent >= kPlayers) return false;
  const Vec3 other = match.Position(opponent);
  if (forward * at.x > other.x * forward) return false;
  if (kAlongBeside_m > std::fabs(at.x - other.x) || std::fabs(at.z - other.z) > kAcrossBeside_m) return false;
  if (aside(match.Course(opponent))) return false;
  const float mine = Length(match.Velocity(man));
  const float his = Length(match.Velocity(opponent));
  if (mine <= his) return true;
  return std::fabs(mine - his) <= match.PerTick(kAsFast_km_h);
}

// No when: the line from the ball to him is more than 22° off the way his side attacks, he is busy (ThinkGoing 3 or more), his order is of kind 1,
// less than 2 s into the run, or he is more than 3 m short of the line. More than 4° off, also no unless an opponent is within 5 m of the place found
// for him or in a 60° cone from him towards it (as far as the place, 5 m at least). Then over when he is more than 8 m along from the ball and an
// opponent is within 3 m of the ball in a 90° cone towards goal (0x140A4FEA0, INF); else no when less than 15 m along, with no opponent in his list,
// or when 0x140695110 says yes (OPEN); else over when the nearest opponent is within 5 m.
bool StraightBeyondTheBall(Match& match) {
  constexpr float kStraight_deg = 22.0f, kNotStraight_deg = 4.0f, kBeyondTheLine_m = -3.0f, kRadius_m = 5.0f, kCone_deg = 60.0f;
  constexpr float kNearBallCone_deg = 90.0f, kNearBallReach_m = 3.0f, kAlong_m = 8.0f, kFarAlong_m = 15.0f, kMarked2 = 12.25f, kFree2 = 25.0f;  // 3.5 m, 5 m
  const uint32_t man = match.Man();
  const Vec3 at = match.Position(man), ball = match.Ball();
  const float from_ball = WayTo(match, ball, at);
  const float goal = match.GoalBearing();
  const float off = std::fabs(Signed(goal - Wrapped(from_ball)));
  if (off > kStraight_deg || match.ThinkGoing(man) >= kBusy) return false;
  if (match.OrderKind(match.Number()) == kKindThatHoldsBack) return false;
  if (uint32_t(match.RunAge()) < uint32_t(match.Fps() * 2)) return false;
  if (!match.IsBeyondTheLine(kBeyondTheLine_m)) return false;
  if (off > kNotStraight_deg) {
    // PES also asks here whether he and the ball lie on the same side of the goal's bearing, and compares one angle with itself: always so.
    match.FindPlace();
    const Vec3 place = match.Place();
    const float to_place = WayTo(match, at, place);
    const float x = at.x - place.x, z = at.z - place.z;
    const float far = std::sqrt(z * z + x * x);
    const float reach = kRadius_m > far ? kRadius_m : far;
    const bool near = match.OpponentsNearThePlace(kRadius_m) != 0;
    const bool in_the_way = match.OpponentInCone(man, to_place, kCone_deg, reach);
    if (!near && !in_the_way) return false;
  }
  if (std::fabs(at.x - ball.x) > kAlong_m && match.OpponentInConeFrom(kPlayers, goal, kNearBallCone_deg, kNearBallReach_m, 0.0f)) return true;
  if (kFarAlong_m > std::fabs(at.x - ball.x)) return false;
  const Near opponent = match.NearestOfOtherSide();
  if (opponent.player >= kPlayers || match.IsMarkedMan()) return false;
  const float nearest2 = match.NearestOfOtherSide().distance2;
  if (std::fabs(at.x - ball.x) > kFarAlong_m && kMarked2 > nearest2) return true;
  return nearest2 <= kFree2;
}

// No when: nobody has the ball, he is more than 11 m from the man who has it, the ball 32 m or more from the middle of their goal, the line to that
// middle more than 47° off his team's way, an opponent in the man on the ball's 50°, 4.5 m cone towards it, he busy at his place, or more than 13 m
// from the ball with no opponent within 5 m. No also when he runs off (a second on, more than 35° off the way and 8 m from the ball), unless the man
// on the ball's motion heads 15° or more off the way to the same side. Then over when, seen from the ball, he lies between the goal's middle and a
// post (taken 0.5 m outside it).
bool InTheWayToGoal(Match& match) {
  constexpr float kBeside2 = 121.0f, kShootingRange2 = 1024.0f, kGoalAhead_deg = 47.0f, kCone_deg = 50.0f, kConeReach_m = 4.5f;
  constexpr float kFromBall2 = 169.0f, kOpponent2 = 25.0f, kRunsOff_deg = 35.0f, kOffFromBall2 = 64.0f, kGoesAhead_deg = 15.0f, kPost_m = 0.5f;
  const uint32_t man = match.Man(), passer = match.ManOnTheBall();
  if (passer >= kPlayers) return false;
  if (match.DistanceSquared(man, passer) > kBeside2) return false;
  const Pitch pitch = match.ThePitch();
  const float goal_x = match.Forward() * pitch.half_length;
  const Vec3 ball = match.Ball();
  const float x = ball.x - goal_x;
  if (!(ball.z * ball.z + x * x < kShootingRange2)) return false;
  const Vec3 middle{goal_x, 0.0f, 0.0f};
  const float to_middle = WayTo(match, ball, middle);
  const float heading = match.Heading();
  if (std::fabs(TurnFromTo(heading, to_middle)) > kGoalAhead_deg) return false;
  if (match.OpponentInCone(passer, to_middle, kCone_deg, kConeReach_m)) return false;
  if (match.ThinkGoing(man) >= kBusy && match.ThinkState(man) == kThinkAtHisPlace) return false;
  const Vec3 at = match.Position(man);
  if (Apart2(at, ball) > kFromBall2 && match.NearestOfOtherSide().distance2 > kOpponent2) return false;
  const Vec3 velocity = match.Velocity(man);
  const int second = int(match.FpsAsFloat() + 0.5f);
  const float speed = std::sqrt(velocity.y * velocity.y + velocity.x * velocity.x + velocity.z * velocity.z);
  const Vec3 then = match.Ahead(man, second, speed);
  const float turn = TurnFromTo(heading, WayTo(match, at, then));
  if (std::fabs(turn) > kRunsOff_deg && Apart2(ball, then) > kOffFromBall2) {
    const float going = match.Bearing(match.Position(passer), match.Aim(passer));
    if (kGoesAhead_deg > std::fabs(TurnFromTo(heading, going))) return false;
    if (SignOf(TurnFromTo(heading, going)) != SignOf(turn)) return false;
  }
  const float him = match.Bearing(ball, at);
  const float post = pitch.goal_half_width + kPost_m;
  const float one = WayTo(match, ball, {goal_x, 0.0f, post}), other = WayTo(match, ball, {goal_x, 0.0f, -post});
  // Between the middle and either post, as plain numbers: PES does not mind the step from 360 to 0.
  const auto between = [&](float side) {
    return side > to_middle ? !(side < him) && !(him < to_middle) : !(him < side) && to_middle >= him;
  };
  return between(one) || between(other);
}

}  // namespace pes::stop_list
