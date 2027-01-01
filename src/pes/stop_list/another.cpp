// Runs another man makes needless: a team-mate has the ball's next run, the free kick or the last touch.
#include <cmath>

#include "rules.hpp"

namespace pes::stop_list {
namespace {

constexpr int kChance = 0x1E;                       // the order of a chance run
constexpr int kKindOfTheRunner = 2, kKindThatHolds = 0x10;  // of the orders' kinds, OPEN
constexpr int kThinkRunning = 0x19;                 // of 0x140A580A0, OPEN

}  // namespace

// No unless he is on a chance run of order kind 2, no wider than where his motion takes him, and that is as wide as the box or wider. Over when a
// team-mate (not him, not the man on the ball) on that side, as wide as the box, within 15 m across of where he is going and less than 12 m short of
// the offside line, is outside the 50°, 50 m cone from him towards the team's way.
bool AnotherChanceRunnerHasIt(Match& match) {
  constexpr float kAcross_m = 15.0f, kShortOfTheLine_m = -12.0f, kCone_deg = 50.0f, kReach_m = 50.0f;
  if (match.State(match.Number()) != kChance || match.OrderKind(match.Number()) != kKindOfTheRunner) return false;
  const uint32_t man = match.Man();
  const Vec3 aim = match.Aim(man);
  if (std::fabs(match.Position(man).z) > std::fabs(aim.z)) return false;
  const float box_half = match.ThePitch().box_half_width;
  if (box_half > std::fabs(aim.z)) return false;
  const uint32_t passer = match.SidesManOnTheBall(match.Side());
  const float side = SignOf(aim.z), heading = match.Heading();
  const uint32_t first = uint32_t(match.Side()) * kTeamSize;
  for (uint32_t mate = first; mate < first + kTeamSize; ++mate) {
    if (mate >= kPlayers || !match.IsOnThePitch(mate) || mate == man || mate == passer) continue;
    const Vec3 other = match.Position(mate);
    if (SignOf(other.z) != side || box_half > std::fabs(other.z) || std::fabs(other.z - aim.z) > kAcross_m) continue;
    if (!match.IsBeyondOffsideLineFor(mate, kShortOfTheLine_m)) continue;
    if (!match.IsPointInCone(man, other, heading, kCone_deg, kReach_m)) return true;
  }
  return false;
}

// Over when a team-mate serves as well for the kick: of his side's men in PES's order the way it attacks, up to the first less far forward than he
// is, not the man on the ball, and able to take part: both of them in positions 3 or 4; or within 5 m of him; or, no more than 45° off the way from
// him to where his motion takes him, he within the team-mate's 40°, 8 m cone from behind (0x140A71260 + 180°), or within 6 m across and 8 m along.
bool AnotherFreeForTheKick(Match& match) {
  constexpr float kNear2 = 25.0f, kOffHisWay_deg = 45.0f, kCone_deg = 40.0f, kReach_m = 8.0f, kAcross_m = 6.0f, kAlong_m = 8.0f;
  constexpr int kPositionThree = 3, kPositionFour = 4;
  const uint32_t passer = match.SidesManOnTheBall(match.Side());
  const uint32_t man = match.Man();
  const Vec3 at = match.Position(man);
  const float forward = match.Forward();
  const float from_behind = Wrapped(match.BearingOfLineWith(man) + 180.0f);
  const int position = match.PositionOf(match.Number());
  const Vec3 aim = match.Aim(man);
  const float his_way = WayTo(match, at, aim);
  for (uint32_t rank = 0; rank < kTeamSize; ++rank) {
    const uint32_t mate = match.MateByForwardness(rank);
    if (mate >= kPlayers || !match.IsOnThePitch(mate) || mate == man || mate == passer) continue;
    const Vec3 other = match.Position(mate);
    if (forward * at.x > forward * other.x) return false;
    if (!match.CanTakePart(mate)) continue;
    const int theirs = match.PositionOf(mate % kTeamSize);
    if ((position == kPositionThree || position == kPositionFour) && (theirs == kPositionFour || theirs == kPositionThree)) return true;
    if (kNear2 > match.DistanceSquared(man, mate)) return true;
    if (std::fabs(TurnFromTo(match.BearingBetween(man, mate), his_way)) > kOffHisWay_deg) continue;
    if (match.IsPointInCone(mate, at, from_behind, kCone_deg, kReach_m)) return true;
    if (kAcross_m > std::fabs(at.z - other.z) && kAlong_m > std::fabs(at.x - other.x)) return true;
  }
  return false;
}

// No unless his motion takes him to the ball's side of the pitch, no wider than the ball. Over when another man of his side on the pitch is on a
// chance run of order kind 0x10.
bool AnotherChanceRunHoldsIt(Match& match) {
  const uint32_t man = match.Man();
  const Vec3 aim = match.Aim(man), ball = match.Ball();
  if (SignOf(ball.z) != SignOf(aim.z) || std::fabs(aim.z) > std::fabs(ball.z)) return false;
  const uint32_t first = uint32_t(match.Side()) * kTeamSize;
  for (uint32_t i = 0; i < kTeamSize; ++i) {
    const uint32_t mate = first + i;
    if (mate >= kPlayers || !match.IsOnThePitch(mate) || mate == man) continue;
    if (match.State(i) == kChance && match.OrderKind(i) == kKindThatHolds) return true;
  }
  return false;
}

// Decided by the first other man of his side on a chance run whose think state is 0x19: over when he and the place the man's motion takes him to lie
// on the same side of the ball across, that place no farther from it than he is.
bool AnotherChanceRunNearer(Match& match) {
  const uint32_t man = match.Man();
  const Vec3 aim = match.Aim(man);
  const uint32_t first = uint32_t(match.Side()) * kTeamSize;
  for (uint32_t i = 0; i < kTeamSize; ++i) {
    const uint32_t mate = first + i;
    if (mate >= kPlayers || !match.IsOnThePitch(mate) || mate == man) continue;
    if (match.State(i) != kChance || match.ThinkState(mate) != kThinkRunning) continue;
    const Vec3 other = match.Position(mate);
    const float ball_z = match.Ball().z;
    if (SignOf(aim.z - ball_z) != SignOf(other.z - ball_z)) return false;
    return !(std::fabs(aim.z - ball_z) > std::fabs(other.z - ball_z));
  }
  return false;
}

// No unless nobody has the ball, its last event is a pass or a shot at most 2 ticks old and no older than the run, the man it was meant for and the
// man who made it (of his side) are not engaged as 0x1408C75C0 asks (the first must not be, the second must). Then over when he is 22 m or more from
// the ball; else no when within 12 m, less than 6.5 m short of the offside line, or more than 60 frames from the ball; else over when an opponent is
// in his 80°, 30 m cone towards the team's way.
bool AnotherHasJustPlayedIt(Match& match) {
  constexpr float kFar2 = 484.0f, kNear2 = 144.0f, kShortOfTheLine_m = -6.5f, kFrames = 60.0f, kCone_deg = 80.0f, kReach_m = 30.0f;
  constexpr int kFresh_ticks = 2;
  if (match.ManOnTheBall() < kPlayers) return false;
  const int age = match.RunAge();
  const int since = int(std::fabs(float(match.Tick() - match.EventTick())));
  if (since > age || since > kFresh_ticks || !IsStrike(match.TouchKind())) return false;
  const uint32_t receiver = match.SideTarget();
  if (receiver >= kPlayers || match.IsEngaged(receiver)) return false;
  const uint32_t toucher = match.EventPlayer();
  if (toucher >= kPlayers || int(toucher >= kTeamSize) != match.Side() || !match.IsEngaged(toucher)) return false;
  const uint32_t man = match.Man();
  const Vec3 at = match.Position(man), ball = match.Ball();
  const float apart2 = Apart2(at, ball);
  if (kFar2 <= apart2) return true;
  if (kNear2 > apart2) return false;
  if (match.IsBeyondOffsideLine(kShortOfTheLine_m)) return false;
  if (match.TeamFramesUntilAtBall(man) > kFrames) return false;
  return match.OpponentInConeUnflagged(man, match.Heading(), kCone_deg, kReach_m);
}

}  // namespace pes::stop_list
