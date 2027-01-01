// Runs ahead of the ball: at their goal, past the man who is about to reach the ball, and the counter's.
#include <cmath>

#include "rules.hpp"

namespace pes::stop_list {
namespace {

float SignOf(float side) { return 0.0f > side ? -1.0f : 1.0f; }

uint32_t Frames(Match& match, float seconds) { return uint32_t(int64_t(match.FpsAsFloat() * seconds + 0.5f)); }

}  // namespace

// Over when all hold. He is past the box line, no more than 2 m outside the posts, running within 32° of the team's way at 80% of 100 m in 12.9 s or
// faster. His side's man on the ball has it within 3 m; he is 5 m or more across from the ball and within 20 m of it, no more than 1 m ahead of it;
// the ball is no more than 2.5 m short of the penalty mark. The nearest opponent is within 70° of the team's way from him; and, unless that opponent
// is away from the ball's side and over 3 m off (or within 30° of the way and over 2.7 m off), he too runs within 32° of the way at that pace. Last,
// two cones, each of which may hold an opponent only if it holds that nearest one too: from the ball towards him (40°, from 3 m to his distance), and
// from him across towards the ball's side (180°, 3 m).
bool OpenForTheSquarePass(Match& match) {
  constexpr float kWiderThanThePosts_m = 2.0f, kWithTheWay_deg = 32.0f, kPace_m = 100.0f, kPace_s = 12.9f, kFast = 0.8f, kOnTheBall2 = 9.0f;
  constexpr float kAcross_m = 5.0f, kShortOfTheMark_m = 2.5f, kNearTheBall2 = 400.0f, kAhead_m = 1.0f, kGoalSide_deg = 70.0f;
  constexpr float kFar2 = 9.0f, kBeside_deg = 30.0f, kBesideFar2 = 7.2900004f, kLaneCone_deg = 40.0f, kLaneFrom_m = 3.0f;
  constexpr float kSideCone_deg = 180.0f, kSideReach_m = 3.0f;
  const uint32_t man = match.Man();
  const float forward = match.Forward();
  const Vec3 at = match.Position(man);
  const Pitch pitch = match.ThePitch();
  if (pitch.box_line > forward * at.x) return false;
  if (std::fabs(at.z) > pitch.goal_half_width + kWiderThanThePosts_m) return false;
  const float course = match.Course(man), heading = match.Heading();
  if (std::fabs(TurnFromTo(heading, course)) > kWithTheWay_deg) return false;
  const Vec3 velocity = match.Velocity(man);
  const float fast = kPace_m / (match.FpsAsFloat() * kPace_s) * kFast;
  if (fast > std::sqrt(velocity.z * velocity.z + velocity.x * velocity.x)) return false;
  const uint32_t passer = match.SidesManOnTheBall(match.Side());
  if (passer >= kPlayers || match.DistanceSquaredToBall(passer) > kOnTheBall2) return false;
  const Vec3 ball = match.Ball();
  const float dz = at.z - ball.z;
  if (kAcross_m > std::fabs(dz)) return false;
  if (pitch.penalty_mark - kShortOfTheMark_m > ball.x * forward) return false;
  const float dx = at.x - ball.x, apart2 = dz * dz + dx * dx;
  if (apart2 > kNearTheBall2) return false;
  if (IsFarther(forward, ball.x, at.x, kAhead_m)) return false;
  const uint32_t opponent = match.NearestOpponent();
  if (opponent >= kPlayers) return false;
  const float off = std::fabs(TurnFromTo(heading, match.BearingBetween(man, opponent)));
  if (off > kGoalSide_deg) return false;
  const float opponent2 = match.DistanceSquared(man, opponent);
  const Vec3 other = match.Position(opponent);
  const bool clear_of_him = (SignOf(other.z - at.z) != SignOf(ball.z - at.z) && opponent2 > kFar2) || (kBeside_deg > off && opponent2 > kBesideFar2);
  if (!clear_of_him) {
    if (std::fabs(TurnFromTo(heading, match.Course(opponent))) > kWithTheWay_deg) return false;
    const Vec3 his = match.Velocity(opponent);
    if (fast > std::sqrt(his.z * his.z + his.x * his.x)) return false;
  }
  const float to_him = match.Bearing(ball, at);
  const float reach = std::sqrt(apart2);
  const bool marker_in_the_lane = match.IsInConeFrom(opponent, kPlayers, to_him, kLaneCone_deg, reach, kLaneFrom_m);
  if (match.OpponentInConeFrom(kPlayers, to_him, kLaneCone_deg, reach, kLaneFrom_m) && !marker_in_the_lane) return false;
  const float across = ball.z > at.z ? 0.0f : 180.0f;
  const bool marker_beside = match.IsInConeFrom(opponent, man, across, kSideCone_deg, kSideReach_m, 0.0f);
  return !match.OpponentInConeFrom(man, across, kSideCone_deg, kSideReach_m, 0.0f) || marker_beside;
}

// Over when: nobody has the ball, his side has a man for it, the ball is past the penalty mark, and where he would be when that man gets to the ball
// is as wide as 2 m inside the goal area's width or wider, on the ball's side, and no more than 0.5 m behind the ball; and he is now 4 m or more from
// the middle.
bool OutWideWhenTheBallIsReached(Match& match) {
  constexpr float kInsideTheGoalArea_m = 2.0f, kBehind_m = -0.5f, kFromTheMiddle_m = 4.0f;
  if (match.ManOnTheBall() < kPlayers) return false;
  const uint32_t man = match.Man(), passer = match.SidesManOnTheBall(match.Side());
  if (passer >= kPlayers) return false;
  const Vec3 ball = match.Ball();
  const Pitch pitch = match.ThePitch();
  const float forward = match.Forward();
  if (pitch.penalty_mark > forward * ball.x) return false;
  const float frames = match.FramesUntilAtBall(passer);
  const float speed = Length(match.Velocity(man));
  const Vec3 then = match.Ahead(man, int(int64_t(frames)), speed);
  if (pitch.goal_area_half_width - kInsideTheGoalArea_m > std::fabs(then.z)) return false;
  if (SignOf(ball.z) != SignOf(then.z)) return false;
  if (!IsFarther(forward, ball.x, then.x, kBehind_m)) return false;
  return kFromTheMiddle_m <= std::fabs(match.Position(man).z);
}

// Over at once when 0x14068CB80 says so (INF: another has the counter). Else no before 2.2 s of the run or 17 m or more short of the offside line.
// Of his side's men in PES's order the way it attacks, up to the first not more than 6 m farther than he is (not himself, not the man on the ball):
// over when one is within 8.5 m across of the place found for him. Else no when his planned place is wider than the goal area; or he is inside the
// box's width, within 20 m across of the ball and no more than 5 m short of the offside line; or he is more than 5 m inside the box's width. Else
// over when the first team-mate on his side of the pitch, towards where his motion takes him, at least as wide as he is, whose planned place is at
// least as wide as his, is no more than 8 m short of the offside line.
bool AnotherCounterRunnerHasIt(Match& match) {
  constexpr float kRunAge_s = 2.2f, kShortOfTheLine_m = -17.0f, kFarther_m = 6.0f, kByHisPlace_m = 8.5f, kByTheBall_m = 20.0f;
  constexpr float kNearTheLine_m = -5.0f, kInsideTheBox_m = 5.0f, kMateShort_m = -8.0f;
  if (match.AnotherHasTheCounter()) return true;
  if (uint32_t(match.RunAge()) < Frames(match, kRunAge_s)) return false;
  if (!match.IsBeyondOffsideLine(kShortOfTheLine_m)) return false;
  const uint32_t man = match.Man();
  match.FindPlace();
  const Vec3 place = match.Place();
  const uint32_t passer = match.SidesManOnTheBall(match.Side());
  const float forward = match.Forward();
  const Vec3 at = match.Position(man);
  for (uint32_t rank = 0; rank < kTeamSize; ++rank) {
    const uint32_t mate = match.MateByForwardness(rank);
    if (mate >= kPlayers || mate == man || mate == passer) continue;
    const Vec3 other = match.Position(mate);
    if (!IsFarther(forward, at.x, other.x, kFarther_m)) break;
    if (!(std::fabs(other.z - place.z) > kByHisPlace_m)) return true;
  }
  const Pitch pitch = match.ThePitch();
  const Vec3 plan = match.PlannedPlace(match.Number());
  if (std::fabs(plan.z) > pitch.goal_area_half_width) return false;
  if (!(pitch.box_half_width <= std::fabs(at.z)) && !(kByTheBall_m <= std::fabs(at.z - match.Ball().z)) &&
      match.IsBeyondOffsideLine(kNearTheLine_m))
    return false;
  const float going_to = SignOf(match.Aim(man).z - at.z);
  if (std::fabs(at.z) <= pitch.box_half_width - kInsideTheBox_m) return false;
  for (uint32_t rank = 0; rank < kTeamSize; ++rank) {
    const uint32_t mate = match.MateByForwardness(rank);
    if (mate >= kPlayers || mate == man || mate == passer) continue;
    const Vec3 other = match.Position(mate);
    if (SignOf(other.z) != SignOf(at.z) || SignOf(other.z - at.z) != going_to || std::fabs(at.z) > std::fabs(other.z)) continue;
    if (std::fabs(plan.z) <= std::fabs(match.PlannedPlace(mate % kTeamSize).z)) return match.IsBeyondOffsideLineFor(mate, kMateShort_m);
  }
  return false;
}

}  // namespace pes::stop_list
