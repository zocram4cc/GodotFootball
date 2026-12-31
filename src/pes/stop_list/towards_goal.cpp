// The goal, the man on the ball and the opponents about him.
#include <cmath>

#include "rules.hpp"

namespace pes::stop_list {
namespace {

constexpr int kThinkNine = 9, kThinkAtHisPlace = 1;  // of 0x140A580A0, OPEN
constexpr int kKindThatHoldsBack = 1;                // of the orders' kinds, OPEN
constexpr int kBusy = 3;                             // of ThinkGoing: this or more, OPEN

float SignOf(float angle) { return 0.0f > angle ? -1.0f : 1.0f; }

float Length(const Vec3& v) { return std::sqrt(v.y * v.y + v.x * v.x + v.z * v.z); }

}  // namespace

// Over: a second into the run an opponent is within 4 m, he runs within 22° of the line from the ball to him, 8.5 m or more along from it, and the
// man on the ball is not turned his way (nobody on it, or a kick: over; turned 40° or more both as he faces and as he goes).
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

// Over: the nearest opponent goes with him. He is 14 m or more ahead of the ball and 12 m from it, runs, turns and looks within 22° of his team's
// way, the opponent stands goalward of him, within half a metre along and 2 m across, and runs that way too at no lower speed, or barely lower.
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

// Over: he is straight between the ball and the goal (within 22°) two seconds into the run, not held back, beyond the line: with opponents about
// the place he makes for, he is over once he is far beyond the ball and no opponent covers the way, or an opponent is near him.
bool StraightBeyondTheBall(Match& match) {
  constexpr float kStraight_deg = 22.0f, kNotStraight_deg = 4.0f, kBeyondTheLine_m = -3.0f, kRadius_m = 5.0f, kCone_deg = 60.0f;
  constexpr float kAlong_m = 8.0f, kFarAlong_m = 15.0f, kMarked2 = 12.25f, kFree2 = 25.0f;  // 3.5 m, 5 m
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
  if (std::fabs(at.x - ball.x) > kAlong_m && match.OpponentOnTheBallsSide(goal)) return true;
  if (kFarAlong_m > std::fabs(at.x - ball.x)) return false;
  const Near opponent = match.NearestOfOtherSide();
  if (opponent.player >= kPlayers || match.IsMarkedMan()) return false;
  const float nearest2 = match.NearestOfOtherSide().distance2;
  if (std::fabs(at.x - ball.x) > kFarAlong_m && kMarked2 > nearest2) return true;
  return nearest2 <= kFree2;
}

// Over: the man on the ball, within 11 m of him and 32 m of their goal with the goal straight ahead and nobody before him, may shoot, and he stands,
// seen from the ball, between the goal's middle and a post. Not while he is busy at his place, nor farther than 13 m from the ball with no opponent
// within 5 m; and not when he runs off to the side the man on the ball is turned from.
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
