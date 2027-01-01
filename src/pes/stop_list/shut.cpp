// The opponents about him, about the ball and on the way between: what makes going on useless.
#include <cmath>

#include "rules.hpp"

namespace pes::stop_list {
namespace {

constexpr int kThinkNineteen = 0x13;  // of 0x140A580A0, OPEN
constexpr int kKindCovered = 0x12;    // of the orders' kinds, OPEN
constexpr int kBusy = 3;              // of ThinkGoing: this or more, OPEN

float SignOf(float side) { return 0.0f > side ? -1.0f : 1.0f; }

// PES's frames of `seconds`: what a run's age is compared with.
uint32_t Frames(Match& match, float seconds) { return uint32_t(int64_t(match.FpsAsFloat() * seconds + 0.5f)); }

}  // namespace

// No when: he is busy (ThinkGoing 3 or more), less than 13 m across from the ball, more than 5 m inside the box's width, or more than 10 m short of
// the box line. Over when nobody of his side is on the ball. Else over only when that man is turned 55° or more from him and no more than 135° off
// the team's way, his formation place is within the goal area's width, within 12 m across of the ball and more than 3 m ahead of it, the nearest
// opponent is within 14 m of him, and an opponent stands in the 80° cone from the man on the ball towards him, up to 5 m beyond him.
bool WayFromTheBallIsShut(Match& match) {
  constexpr float kAcross_m = 13.0f, kInsideTheBox_m = 5.0f, kShortOfTheBox_m = 10.0f, kTurnedFromHim_deg = 55.0f, kTurnedFromTheWay_deg = 135.0f;
  constexpr float kPlaceAcross_m = 12.0f, kPlaceAhead_m = 3.0f, kOpponent2 = 196.0f, kBeyondHim_m = 5.0f, kCone_deg = 80.0f;
  const uint32_t man = match.Man();
  if (match.ThinkGoing(man) >= kBusy) return false;
  const Vec3 ball = match.Ball(), at = match.Position(man);
  if (kAcross_m > std::fabs(ball.z - at.z)) return false;
  const Pitch pitch = match.ThePitch();
  if (pitch.box_half_width - kInsideTheBox_m > std::fabs(at.z)) return false;
  const float forward = match.Forward();
  if (pitch.box_line - kShortOfTheBox_m > forward * at.x) return false;
  const uint32_t passer = match.SidesManOnTheBall(match.Side());
  if (passer >= kPlayers) return true;
  const float facing = match.Facing(passer);
  const float to_him = match.BearingBetween(passer, man);
  if (kTurnedFromHim_deg > std::fabs(TurnFromTo(facing, to_him))) return false;
  if (std::fabs(TurnFromTo(facing, match.Heading())) > kTurnedFromTheWay_deg) return false;
  const Vec3 place = match.FormationPlace(match.Number());
  if (std::fabs(place.z) > pitch.goal_area_half_width || std::fabs(place.z - ball.z) > kPlaceAcross_m) return false;
  if (!IsFarther(forward, ball.x, place.x, kPlaceAhead_m)) return false;
  if (match.NearestOfOtherSide().distance2 > kOpponent2) return false;
  const float reach = match.Distance(passer, man) + kBeyondHim_m;
  return match.OpponentInCone(passer, to_him, kCone_deg, reach);
}

// Over when: not in think state 0x13, 1.8 s into the run, no more than 2 m short of the box line, not busy, slower than 90% of 100 m in 22.5 s,
// within 20 m of the ball, and an opponent no farther across from the ball than he is has him within 3.5 m in the half circle towards the team's way.
bool StandingInCover(Match& match) {
  constexpr float kRunAge_s = 1.8f, kShortOfTheBox_m = 2.0f, kPace_m = 100.0f, kPace_s = 22.5f, kSlow = 0.9f, kBall2 = 400.0f;
  constexpr float kAskedCone_deg = 200.0f, kCone_deg = 180.0f, kReach_m = 3.5f;
  const uint32_t man = match.Man();
  if (match.ThinkState(man) == kThinkNineteen) return false;
  const float box_line = match.ThePitch().box_line;
  if (uint32_t(match.RunAge()) < Frames(match, kRunAge_s)) return false;
  const float forward = match.Forward();
  Vec3 at = match.Position(man);
  if (box_line - kShortOfTheBox_m > forward * at.x) return false;
  const int going = match.ThinkGoing(man);
  const Vec3 velocity = match.Velocity(man);
  float slow = kPace_m / (match.FpsAsFloat() * kPace_s);
  if (going >= kBusy) return false;
  slow *= kSlow;
  if (Length(velocity) > slow) return false;
  at = match.Position(man);
  const Vec3 ball = match.Ball();
  if (Apart2(at, ball) > kBall2) return false;
  const float heading = match.Heading();
  match.OpponentInCone(man, heading, kAskedCone_deg, kReach_m);  // PES asks this and drops the answer
  for (uint32_t rank = 0; rank < kTeamSize; ++rank) {
    const uint32_t opponent = match.OpponentByDistance(rank);
    if (opponent >= kPlayers) continue;
    const Vec3 other = match.Position(opponent);
    if (std::fabs(other.z - ball.z) > std::fabs(at.z - ball.z)) continue;
    if (match.IsInConeFrom(opponent, man, heading, kCone_deg, kReach_m, 0.0f)) return true;
  }
  return false;
}

// No when: less than 1.2 s into the run, more than 3.5 m short of the line, or his order's kind is 0x12. No when he is less than 3 m wider than the
// box or narrower and: more than 4 m across from the ball, or more than 1 m inside the box's width, or the place found for him is over 4 m away
// across, towards the middle. No when: less than 8 m along from the ball, not ahead of it, more than 36° off the team's way as seen from the ball,
// no opponent within 8 m, the nearest one not within 8 m in the 200° cone towards the team's way; that opponent on the ball's same side as he is and
// farther across; or, half a second on, the way from where he will be to the place more than 45° off the team's way with the place over 5 m across
// from the opponent. Else over when 0x140695110 says no (OPEN).
bool CoveredAheadOfTheBall(Match& match) {
  constexpr float kRunAge_s = 1.2f, kBeyondTheLine_m = -3.5f, kWider_m = 3.0f, kFromBallAcross_m = 4.0f, kInsideTheBox_m = 1.0f, kPlaceOff_m = 4.0f;
  constexpr float kAlong_m = 8.0f, kOffTheWay_deg = 36.0f, kNear_m = 8.0f, kCone_deg = 200.0f, kSoon_s = 0.5f, kPlaceTurn_deg = 45.0f;
  constexpr float kPlaceFromHim_m = 5.0f;
  const uint32_t man = match.Man();
  if (uint32_t(match.RunAge()) < Frames(match, kRunAge_s)) return false;
  if (!match.IsBeyondTheLine(kBeyondTheLine_m)) return false;
  if (match.OrderKind(match.Number()) == kKindCovered) return false;
  const Vec3 at = match.Position(man), ball = match.Ball();
  const float box_half = match.ThePitch().box_half_width;
  match.FindPlace();
  const Vec3 place = match.Place();
  if (!(box_half + kWider_m <= std::fabs(at.z))) {
    if (std::fabs(at.z - ball.z) > kFromBallAcross_m || box_half - kInsideTheBox_m > std::fabs(at.z)) return false;
    if (!(std::fabs(at.z - place.z) <= kPlaceOff_m) && SignOf(place.z - at.z) == SignOf(0.0f - at.z)) return false;
  }
  if (kAlong_m > std::fabs(at.x - ball.x)) return false;
  if (!IsFarther(match.Forward(), ball.x, at.x, 0.0f)) return false;
  const float from_ball = match.Bearing(ball, at), heading = match.Heading();
  if (std::fabs(TurnFromTo(heading, from_ball)) > kOffTheWay_deg) return false;
  if (!match.OpponentsNearHim(kNear_m)) return false;
  const uint32_t opponent = match.NearestOpponent();
  if (opponent >= kPlayers || !match.IsInConeFrom(opponent, man, heading, kCone_deg, kNear_m, 0.0f)) return false;
  const Vec3 other = match.Position(opponent);
  if (SignOf(at.z - ball.z) == SignOf(other.z - ball.z) && std::fabs(other.z - ball.z) > std::fabs(at.z - ball.z)) return false;
  const uint32_t ticks = Frames(match, kSoon_s);
  const Vec3 move = match.MovePerTick(man);
  const float z = float(ticks) * move.z + at.z, x = float(ticks) * move.x + at.x;
  const float to_place = WayTo(match, {x, 0.0f, z}, place);
  if (std::fabs(TurnFromTo(heading, to_place)) > kPlaceTurn_deg && std::fabs(place.z - other.z) > kPlaceFromHim_m) return false;
  return !match.IsMarkedMan();
}

// No unless a ball to him would be cut off. Then over when: 2.2 s into the run, no more than 2.5 m short of the line, ThinkGoing under 2 (or the
// motion of his body is 3), 17 m or more from the ball, no more than 2 m inside the box's width or wider, 10 m or more along from the ball and ahead
// of it, the nearest opponent has him within 8 m in the 200° cone towards the team's way and is not on the ball's same side farther across, and
// 0x140695110 says no (OPEN).
bool WaitedBehindAShutWay(Match& match, bool cut_off) {
  constexpr float kRunAge_s = 2.2f, kBeyondTheLine_m = -2.5f, kBall2 = 289.0f, kInsideTheBox_m = 2.0f, kAlong_m = 10.0f;
  constexpr float kCone_deg = 200.0f, kReach_m = 8.0f;
  constexpr int kWaiting = 2, kStanding = 3;  // of ThinkGoing and of his motion, OPEN
  if (!cut_off) return false;
  const uint32_t man = match.Man();
  if (uint32_t(match.RunAge()) < Frames(match, kRunAge_s)) return false;
  if (!match.IsBeyondTheLine(kBeyondTheLine_m)) return false;
  const int going = match.ThinkGoing(man), motion = match.DoingNow(man);
  if (going >= kWaiting && motion != kStanding) return false;
  const Vec3 at = match.Position(man), ball = match.Ball();
  if (!(kBall2 <= Apart2(at, ball))) return false;
  if (!(match.ThePitch().box_half_width - kInsideTheBox_m <= std::fabs(at.z))) return false;
  if (kAlong_m > std::fabs(at.x - ball.x)) return false;
  if (!IsFarther(match.Forward(), ball.x, at.x, 0.0f)) return false;
  const uint32_t opponent = match.NearestOpponent();
  if (opponent >= kPlayers || !match.IsInConeFrom(opponent, man, match.Heading(), kCone_deg, kReach_m, 0.0f)) return false;
  const Vec3 other = match.Position(opponent);
  if (SignOf(at.z - ball.z) == SignOf(other.z - ball.z) && std::fabs(other.z - ball.z) > std::fabs(at.z - ball.z)) return false;
  return !match.IsMarkedMan();
}

}  // namespace pes::stop_list
