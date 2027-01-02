// Runs into the box for a cross that will not come to him.
#include <cmath>

#include "rules.hpp"

namespace pes::stop_list {
namespace {

constexpr int kCenteringGet = 0x26;                 // the order of a man who goes for a cross
constexpr int kNoWord = 0x30, kWordStaysBack = 0x0E;  // of the coach's words, INF

}  // namespace

// No unless the coach has no word for him, he is 3.5 m or more outside the goal area's width, past a line 1 m short of the penalty mark, less than
// 5 m short of the offside line or past it, no wider than the ball and on its side, and his side is about to cross. Then over when he and the ball
// are both less than 2.5 m short of the goal area's line or past it. Else no unless he is past a line 40% of the way from the mark to that line; then
// over when an opponent on the pitch, other than the goalkeeper, can cut a ball of 75 km/h from the ball to him, aimed 4 m along the team's way.
bool NoCrossCanReachHim(Match& match) {
  constexpr float kOutsideTheGoalArea_m = 3.5f, kShortOfTheMark_m = 1.0f, kShortOfTheLine_m = -5.0f, kShortOfTheGoalArea_m = 2.5f;
  constexpr float kShare = 40.0f, kWhole = 100.0f, kAhead_m = 4.0f, kCross_mps = 75.0f / 3.6f;
  if (match.CoachsWordFor(match.Number()) != kNoWord) return false;
  const Vec3 at = match.Position(match.Man());
  const Pitch pitch = match.ThePitch();
  if (pitch.goal_area_half_width + kOutsideTheGoalArea_m > std::fabs(at.z)) return false;
  const float forward = match.Forward();
  if (pitch.penalty_mark - kShortOfTheMark_m > forward * at.x) return false;
  if (!match.IsBeyondOffsideLine(kShortOfTheLine_m)) return false;
  const Vec3 ball = match.Ball();
  if (std::fabs(at.z) > std::fabs(ball.z) || SignOf(ball.z) != SignOf(at.z)) return false;
  if (!match.SideIsCrossing()) return false;
  const float line = pitch.goal_area_line - kShortOfTheGoalArea_m;
  if (forward * at.x > line && forward * ball.x > line) return true;
  if ((pitch.goal_area_line - pitch.penalty_mark) * kShare / kWhole + pitch.penalty_mark > forward * at.x) return false;
  match.AimAhead(Wrapped(match.Heading()), kAhead_m);
  const uint32_t first = uint32_t(match.Side() ^ 1) * kTeamSize;
  for (uint32_t rank = 0; rank < kTeamSize; ++rank) {
    if (!match.IsOnThePitch(first + rank) || !match.IsOpponentOutfield(rank)) continue;
    if (match.FramesToCutBall(first + rank, kCross_mps) >= 0.0f) return true;
  }
  return false;
}

// No unless 0x1405A5FF0 allows it, the coach's word is not 0x0E, he is on the ball's side, 5 m or more inside the box's width or narrower, not
// going inwards by more than 4 m, 15 m or more past halfway, his side has a man on the ball, is about to cross, and the ball is less than 10 m
// short of the box line or past it. Then over when no opponent is in that man's 90°, 40 m cone towards the team's way.
bool NotNeededForTheCross(Match& match) {
  constexpr float kInsideTheBox_m = 5.0f, kInwards_m = 4.0f, kPastHalfway_m = 15.0f, kShortOfTheBox_m = 10.0f, kCone_deg = 90.0f, kReach_m = 40.0f;
  if (!match.MayBeSentForTheCross()) return false;
  if (match.CoachsWordFor(match.Number()) == kWordStaysBack) return false;
  const uint32_t man = match.Man();
  const Vec3 at = match.Position(man), ball = match.Ball();
  if (SignOf(at.z) != SignOf(ball.z)) return false;
  const Pitch pitch = match.ThePitch();
  if (std::fabs(at.z) > pitch.box_half_width - kInsideTheBox_m) return false;
  const Vec3 aim = match.Aim(man);
  if (!(std::fabs(at.z) <= std::fabs(aim.z)) && std::fabs(at.z - aim.z) > kInwards_m) return false;
  const float forward = match.Forward();
  if (kPastHalfway_m > forward * at.x) return false;
  const float heading = match.Heading();
  const uint32_t passer = match.SidesManOnTheBall(match.Side());
  if (passer >= kPlayers || !match.SideIsCrossing()) return false;
  if (!(forward * ball.x > pitch.box_line - kShortOfTheBox_m)) return false;
  return !match.OpponentInCone(passer, heading, kCone_deg, kReach_m);
}

// No unless the ball is at the byline, he is less than 1 m short of the box line or past it, 2 m or more outside the goal area's width, and his
// motion does not take him inside that width. Held to the run: also no unless he is as wide as the box or wider, no more than 7 m ahead of the ball
// and within 12 m of it. Over when: within 3 m across of the ball, wider than it, or the ball less than 1.5 m outside the box's width or narrower,
// or past the penalty mark, or he can be at it within 60 frames; or nobody is the man the ball is for. Else over unless all of these hold: an
// opponent within 8 m of him, no wider than that man, not 1.5 m or more behind him and within 95° of the team's way from him; he not more than 6 m
// farther forward than that man; no opponent in his 50°, 50 m cone; and, of the team-mates in PES's order the way it attacks, one on his side of
// the ball who goes for the cross, or is past the box line inside the goal area's width, before the first one more than 5 m short of the box line.
bool NoCrossComing(Match& match, bool held) {
  constexpr float kShortOfTheBox_m = 1.0f, kOutsideTheGoalArea_m = 2.0f, kHeldAhead_m = 7.0f, kHeldNear2 = 144.0f, kAcross_m = 3.0f;
  constexpr float kOutsideTheBox_m = 1.5f, kSoon_frames = 60.0f, kNear2 = 64.0f, kBehindHim_m = -1.5f, kGoalSide_deg = 95.0f;
  constexpr float kFartherForward_m = 6.0f, kCone_deg = 50.0f, kReach_m = 50.0f, kBehindTheBox_m = 5.0f;
  if (!match.BallAtTheByline()) return false;
  const uint32_t man = match.Man();
  const Vec3 at = match.Position(man);
  const float forward = match.Forward();
  const Pitch pitch = match.ThePitch();
  if (pitch.box_line - kShortOfTheBox_m > forward * at.x) return false;
  if (pitch.goal_area_half_width + kOutsideTheGoalArea_m > std::fabs(at.z)) return false;
  if (pitch.goal_area_half_width > std::fabs(match.Aim(man).z)) return false;
  const Vec3 ball = match.Ball();
  if (held) {
    if (pitch.box_half_width > std::fabs(at.z)) return false;
    if (IsFarther(forward, ball.x, at.x, kHeldAhead_m)) return false;
    if (Apart2(at, ball) > kHeldNear2) return false;
  }
  if (kAcross_m > std::fabs(at.z - ball.z)) return true;
  if (std::fabs(at.z) > std::fabs(ball.z)) return true;
  if (pitch.box_half_width + kOutsideTheBox_m > std::fabs(ball.z)) return true;
  if (forward * ball.x > pitch.penalty_mark) return true;
  if (kSoon_frames > match.TeamFramesUntilAtBall(man)) return true;
  const uint32_t target = match.SideTarget();
  if (target >= kPlayers) return true;
  const Vec3 his = match.Position(target);
  const float heading = match.Heading();
  bool marked = false;
  for (uint32_t rank = 0; rank < kTeamSize && !marked; ++rank) {
    const Near opponent = match.OpponentAtRank(rank);
    if (opponent.player >= kPlayers || opponent.distance2 > kNear2) return true;
    const Vec3 other = match.Position(opponent.player);
    if (std::fabs(other.z) > std::fabs(his.z) || !IsFarther(forward, his.x, other.x, kBehindHim_m)) continue;
    marked = !(std::fabs(TurnFromTo(heading, match.Bearing(his, other))) > kGoalSide_deg);
  }
  if (!marked) return true;
  if (forward * at.x > his.x * forward && std::fabs(his.x - at.x) > kFartherForward_m) return true;
  if (match.OpponentInCone(man, heading, kCone_deg, kReach_m)) return true;
  for (uint32_t rank = 0; rank < kTeamSize; ++rank) {
    const uint32_t mate = match.MateByForwardness(rank);
    if (mate >= kPlayers) return true;
    if (mate == man || mate == target) continue;
    const Vec3 other = match.Position(mate);
    if (pitch.box_line - kBehindTheBox_m > forward * other.x) return true;
    if (SignOf(at.z - ball.z) != SignOf(other.z - ball.z)) continue;
    if (match.State(mate % kTeamSize) == kCenteringGet) return false;
    if (forward * other.x > pitch.box_line && pitch.goal_area_half_width > std::fabs(other.z)) return false;
  }
  return true;
}

}  // namespace pes::stop_list
