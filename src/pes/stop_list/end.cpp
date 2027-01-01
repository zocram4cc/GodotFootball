// The list's end, asked of a man his order does not hold to the run, and what is asked after it: no way left from the ball to him.
#include <cmath>

#include "rules.hpp"

namespace pes::stop_list {
namespace {

constexpr int kThinkOne = 1, kThinkKick = 0x12, kThinkKeeps = 0x13, kThinkFive = 5, kThinkBackPost = 0x19;  // of 0x140A580A0, OPEN
constexpr int kOverlap = 0x27;  // the order of an overlapping run
constexpr int kBusy = 3;        // of ThinkGoing: this or more, OPEN

// The way of `player`'s path over the line across the pitch through the ball: where its first point beyond the ball and the one before lie.
bool CrossesTheBallsLine(Match& match, uint32_t player, int points, Vec3& out) {
  const float forward = match.Forward(), ball_x = match.Ball().x;
  int index = 0;
  for (; index < points; ++index)
    if (forward * match.PathPoint(player, uint8_t(index)).x > forward * ball_x) break;
  if (index >= points || index == 0) return false;
  const Vec3 beyond = match.PathPoint(player, uint8_t(index)), before = match.PathPoint(player, uint8_t(index - 1));
  return match.CrossesLineAcross(beyond, before, ball_x, out);
}

}  // namespace

// `place` is the one the runs work out for him. No unless his side has a man on the ball, the ball is as wide as the box or wider and he is on its
// side, no wider than it; and, when he is 5 m or more ahead of it, unless it is also no 10 m or more short of the other side's line. Then no when
// the place is narrower than the goal area's width and 0.8 m (the box's, with the ball 12 m or more short of the box line); else over when
// 0x140694EE0 says yes (OPEN). With `flag` the distances ahead and short grow by 0.8 m and the widths shrink by it.
bool PlaceOffTheCross(Match& match, const Vec3& place, uint8_t flag) {
  constexpr float kAhead_m = 5.0f, kShortOfTheLine_m = -10.0f, kByTheBox_m = 12.0f, kWider_m = 0.8f, kFlagged_m = 0.8f;
  if (match.SidesManOnTheBall(match.Side()) >= kPlayers) return false;
  const Vec3 ball = match.Ball();
  const Pitch pitch = match.ThePitch();
  if (pitch.box_half_width > std::fabs(ball.z)) return false;
  const Vec3 at = match.Position(match.Man());
  if (SignOf(at.z) != SignOf(ball.z) || std::fabs(at.z) > std::fabs(ball.z)) return false;
  const float extra = flag ? kFlagged_m : 0.0f, forward = match.Forward();
  const float line = match.OffsideLine(match.Side() ^ 1);
  if (IsFarther(forward, ball.x, at.x, extra + kAhead_m) && !IsFarther(forward, line, ball.x, kShortOfTheLine_m - extra)) return false;
  const float width = forward * ball.x > pitch.box_line - kByTheBox_m ? pitch.goal_area_half_width : pitch.box_half_width;
  if (width + kWider_m - extra > std::fabs(place.z)) return false;
  return match.CrossSideAllows(flag);
}

// No unless his think state is 1 or 0x12, 1 s into the run and the ball no farther forward than he is. Over when none of these lies in the analysis's
// arcs (0x140A72180, INF) as seen from the ball: the place found for him (adjusted), and ten points 0 to 45 m from him towards where his motion
// takes him.
bool NoAngleToBeFound(Match& match) {
  constexpr float kRunAge_s = 1.0f, kStep_m = 5.0f;
  constexpr int kPoints = 10;
  const uint32_t man = match.Man();
  const int think = match.ThinkState(man);
  if (think != kThinkOne && think != kThinkKick) return false;
  if (uint32_t(match.RunAge()) < Frames(match, kRunAge_s)) return false;
  const float forward = match.Forward();
  const Vec3 ball = match.Ball(), at = match.Position(man);
  if (!(forward * ball.x <= forward * at.x)) return false;
  match.FindPlace();
  const float to_place = WayTo(match, ball, match.AdjustedPlace());
  if (match.IsInTheBallsArcs(to_place)) return false;
  const float going = match.Bearing(at, match.Aim(man));
  if (match.IsInTheBallsArcs(to_place)) return false;  // PES asks the same again here
  for (int i = 0; i < kPoints; ++i) {
    const Vec3 point = match.Stepped(at, Wrapped(going), float(i) * kStep_m);
    if (match.IsInTheBallsArcs(WayTo(match, ball, point))) return false;
  }
  return true;
}

// No when his think state is 0x13, he is short of the penalty mark, less than 1.5 m outside the posts, wider than the ball, or within 6 m across of
// it. Then over when, of the other side's men in PES's order the way his side attacks, one no farther across from the ball than he is comes before
// the first that is less far forward than he is.
bool CoveredOutWide(Match& match) {
  constexpr float kOutsideThePosts_m = 1.5f, kAcross_m = 6.0f;
  const uint32_t man = match.Man();
  if (match.ThinkState(man) == kThinkKeeps) return false;
  const float forward = match.Forward();
  const Pitch pitch = match.ThePitch();
  const Vec3 at = match.Position(man);
  if (pitch.penalty_mark > forward * at.x) return false;
  if (pitch.goal_half_width + kOutsideThePosts_m > std::fabs(at.z)) return false;
  const Vec3 ball = match.Ball();
  if (std::fabs(ball.z) > std::fabs(at.z) || kAcross_m > std::fabs(at.z - ball.z)) return false;
  for (uint32_t rank = 0; rank < kTeamSize; ++rank) {
    const uint32_t opponent = match.OpponentByForwardness(rank);
    if (opponent >= kPlayers) return false;
    const Vec3 other = match.Position(opponent);
    if (forward * at.x > forward * other.x) return false;
    if (!(std::fabs(other.z - ball.z) > std::fabs(at.z - ball.z))) return true;
  }
  return false;
}

// No when his think state is 5 or 0x19, he is ahead of the ball, or his path does not go on past it. Over when a team-mate behind the ball who can
// take part is no farther than the man from where that path crosses the line across the pitch through the ball. (PES goes over the man's own path
// once more for each team-mate.)
bool TeamMateStandsBetween(Match& match) {
  constexpr float kAcross_m = 6.0f;
  const uint32_t man = match.Man();
  const int think = match.ThinkState(man);
  if (think == kThinkFive || think == kThinkBackPost) return false;
  const float forward = match.Forward();
  const Vec3 at = match.Position(man), ball = match.Ball();
  if (IsFarther(forward, ball.x, at.x, 0.0f)) return false;
  const int points = match.PathPoints(man);
  Vec3 crossing;
  if (!points || !CrossesTheBallsLine(match, man, points, crossing)) return false;
  const float his2 = Apart2(at, crossing);
  const uint32_t first = uint32_t(match.Side()) * kTeamSize;
  for (uint32_t mate = first; mate < first + kTeamSize; ++mate) {
    if (mate >= kPlayers || !match.IsOnThePitch(mate) || mate == man || !match.CanTakePart(mate)) continue;
    const Vec3 other = match.Position(mate);
    if (IsFarther(forward, ball.x, other.x, 0.0f)) continue;
    const int again = match.PathPoints(man);
    Vec3 second;
    if (!again || !CrossesTheBallsLine(match, man, again, second)) continue;
    if (SignOf(crossing.z - ball.z) != SignOf(second.z - ball.z) || std::fabs(crossing.z - second.z) > kAcross_m) continue;
    if (Apart2(other, second) <= his2) return true;
  }
  return false;
}

// No unless the ball is past the penalty mark, inside the box's width and outside the goal area's. Over when where he will be in 0.3 s is past the
// mark, on the ball's side, inside the box's width and outside the goal area's; or else the place found for him is all that but the side.
bool CrossCannotReachHim(Match& match) {
  constexpr float kSoon_s = 0.3f;
  const Vec3 ball = match.Ball();
  const Pitch pitch = match.ThePitch();
  const float forward = match.Forward();
  if (pitch.penalty_mark > forward * ball.x) return false;
  if (!(std::fabs(ball.z) <= pitch.box_half_width) || pitch.goal_area_half_width > std::fabs(ball.z)) return false;
  const uint32_t man = match.Man();
  const uint32_t ticks = Frames(match, kSoon_s);
  const Vec3 at = match.Position(man), move = match.MovePerTick(man);
  const float z = float(ticks) * move.z + at.z, x = float(ticks) * move.x + at.x;
  if (SignOf(z) != SignOf(ball.z)) return false;
  if (forward * x > pitch.penalty_mark && pitch.box_half_width > std::fabs(z) && std::fabs(z) > pitch.goal_area_half_width) return true;
  match.FindPlace();
  const Vec3 place = match.Place();
  return forward * place.x > pitch.penalty_mark && pitch.box_half_width > std::fabs(place.z) && std::fabs(place.z) > pitch.goal_area_half_width;
}

// Over when the ball is past the penalty mark and the place found for him is on the other side of the pitch, outside the goal area's width and 8 m
// or more across from the ball.
bool PlaceAcrossTheGoal(Match& match) {
  constexpr float kAcross_m = 8.0f;
  const Pitch pitch = match.ThePitch();
  const Vec3 ball = match.Ball();
  if (pitch.penalty_mark > match.Forward() * ball.x) return false;
  match.FindPlace();
  const Vec3 place = match.Place();
  if (SignOf(place.z) == SignOf(ball.z)) return false;
  if (pitch.goal_area_half_width > std::fabs(place.z)) return false;
  return kAcross_m <= std::fabs(ball.z - place.z);
}

// No unless the place found for him is no more than 2 m inside the box's width or wider, and he can be at the ball within 20 frames. Decided by the
// first overlapping team-mate on the place's side of the pitch: over when he is within 6 m along of him, or he is less than 7 m short of the
// offside line or past it, or else when he is less than 10 m short of the box line or past it.
bool OverlapTakesTheRoom(Match& match) {
  constexpr float kInsideTheBox_m = 2.0f, kFrames = 20.0f, kAlong_m = 6.0f, kShortOfTheLine_m = -7.0f, kShortOfTheBox_m = 10.0f;
  match.FindPlace();
  const Vec3 place = match.Place();
  const Pitch pitch = match.ThePitch();
  if (!(pitch.box_half_width - kInsideTheBox_m <= std::fabs(place.z))) return false;
  const uint32_t man = match.Man();
  if (man < kPlayers && match.TeamSoonest(man) > kFrames) return false;
  const float forward = match.Forward();
  const Vec3 at = match.Position(man);
  const uint32_t first = uint32_t(match.Side()) * kTeamSize;
  for (uint32_t i = 0; i < kTeamSize; ++i) {
    const uint32_t mate = first + i;
    if (mate >= kPlayers || !match.IsOnThePitch(mate) || mate == man || match.State(i) != kOverlap) continue;
    const Vec3 other = match.Position(mate);
    if (SignOf(other.z) != SignOf(place.z)) continue;
    if (kAlong_m > std::fabs(other.x - at.x)) return true;
    if (match.IsBeyondOffsideLineFor(mate, kShortOfTheLine_m)) return true;
    return forward * other.x > pitch.box_line - kShortOfTheBox_m;
  }
  return false;
}

// Over when: 0.3 s into the run, past the box line, not busy, more than 3 m ahead of the ball, 12 m or more from it, and less than 1 m short of the
// offside line or past it.
bool TooCloseBeyondTheBall(Match& match) {
  constexpr float kRunAge_s = 0.3f, kAhead_m = 3.0f, kNear2 = 144.0f, kShortOfTheLine_m = -1.0f;
  if (uint32_t(match.RunAge()) < Frames(match, kRunAge_s)) return false;
  const uint32_t man = match.Man();
  const float forward = match.Forward();
  const Vec3 at = match.Position(man);
  if (match.ThePitch().box_line > forward * at.x) return false;
  if (match.ThinkGoing(man) >= kBusy) return false;
  const Vec3 ball = match.Ball();
  if (!IsFarther(forward, ball.x, at.x, kAhead_m)) return false;
  if (kNear2 > Apart2(at, ball)) return false;
  return match.IsBeyondOffsideLine(kShortOfTheLine_m);
}

}  // namespace pes::stop_list
