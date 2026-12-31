// How far from the ball he is, how the man on the ball stands to him, and whether he is beyond the line.
#include <cmath>

#include "../angles.hpp"
#include "../vectors.hpp"
#include "numbers.hpp"
#include "parts.hpp"

namespace pes::run_stop {
namespace {

constexpr uint32_t kTeamSize = 11;

// 1 up to `near`, 0 from `far` on, and between them what the line from there gives.
float Share(float distance, float near, float far, float fall) {
  return near >= distance ? 1.0f : !(distance >= far) ? (distance - far) / fall : 0.0f;
}

// The smaller of the angles by which the man on the ball, as he moves and as he faces, is turned from `bearing`.
float TurnedBy(Runner& r, float kick, float bearing) {
  const float moving = AngleBetween(kick, Wrapped(bearing)), facing = AngleBetween(r.match.Facing(r.on_ball), Wrapped(bearing));
  return moving < facing ? moving : facing;
}

float BearingOfThePlace(Runner& r, const Vec3& from, const Vec3& place) {
  if (place.z == from.z && place.x == from.x) return 0.0f;
  float way = r.match.Atan2(place.x - from.x, place.z - from.z);
  if (0.0f > way) way += kFullTurn_rad;
  return way * kDegreesPerRadian;
}

// Far from the ball and well across from it, with the man on the ball turned away from where he is.
bool TurnedFromAfar(Runner& r) {
  Match& match = r.match;
  const Vec3 at = match.Position(r.man), ball = match.Ball();
  const float across = std::fabs(at.z - ball.z);
  if (!(r.from_ball2 >= kAway_m2) || !(across > kWide_m) || !r.Ahead(ball.x, at.x, kNotFarBehindBall_m)) return false;
  if (match.Says(Reason::kManOnTheBallIsFree)) return false;
  const float kick = match.KickBearing(r.on_ball);
  if (match.TheRun() == runs::kSecondLine) return false;
  const float to_place = match.Bearing(ball, match.ThinkPlace());
  const float heading = match.TeamHeading(), facing = match.Facing(r.on_ball);
  const float from_forward = AngleBetween(Wrapped(heading), facing);
  if (kFacesForward_deg > from_forward && kNearAcross_m > across && kTowardHim_deg > AngleBetween(facing, Wrapped(to_place))) return false;
  const float line = match.LineOfHisSide();
  if (kFacesForward_deg > from_forward && kInTheChannel_m > across && across > kBeside_m && kLevel_m > std::fabs(at.x - ball.x) &&
      !r.Ahead(ball.x, at.x, kAheadOfTheBall_m) && r.Ahead(line, ball.x, kNotWellShort_m))
    return false;
  if (kSideways_deg > from_forward && kSameChannel_m > across) {
    const Vec3 place = match.ThinkPlace();
    const bool same_side = (0.0f > place.z - at.z) == (0.0f > ball.z - at.z);
    if (same_side && (kSameDepthAsBall_m > std::fabs(place.z - ball.z) || std::fabs(place.z - at.z) > std::fabs(ball.z - at.z)) &&
        r.Ahead(ball.x, at.x, 0.0f) && kJustAhead_m > std::fabs(ball.x - at.x))
      return false;
  }
  const float turned = TurnedBy(r, kick, match.Bearing(ball, at));
  const float share = Share(std::sqrt(r.from_ball2), kTurnNear_m, kTurnFar_m, kTurnFall);
  const float allowed = share * kTurnMore_deg + kTurnAllowed_deg;
  const float behind = AngleBetween(facing, Wrapped(BearingOfThePlace(r, ball, match.Place())));
  if (!(turned > allowed) || match.Says(Reason::kRunningBesideTheBall)) return false;
  return !match.IsBeyondOffsideLine(kWellShortOfTheLine_m) || behind > kPlaceBehindHim_deg;
}

// A counter runner goes on with his order only if a team-mate is near and on his way.
bool HasAMateBeside(Runner& r) {
  Match& match = r.match;
  const float way = match.BearingInTurn(match.Position(r.man), match.ThinkPlace());
  for (uint32_t mate = r.side * kTeamSize; mate < r.side * kTeamSize + kTeamSize; ++mate) {
    if (mate == r.man || mate >= kPlayers || !match.IsOnThePitch(mate) || !match.Says(Reason::kMateCanTakeThePass, mate)) continue;
    if (match.DistanceSquaredBetween(r.man, mate) > kMateNear_m2) continue;
    if (!(std::fabs(TurnFromTo(way, match.BearingBetween(r.man, mate))) > kMateAhead_deg)) return true;
  }
  return false;
}

bool IsFreeToGoOn(Runner& r) {
  return r.match.Says(Reason::kFreeNearTheBall, kPlayers, r.cut_off) || r.match.Says(Reason::kOpenBeforeGoal, kPlayers, r.cut_off);
}

}  // namespace

// Far from the ball: unless his order holds him, his side must still want him there; the ball must not leave him far behind it.
std::optional<bool> FarFromTheBall(Runner& r) {
  Match& match = r.match;
  const bool counter = match.TheRun() == runs::kCounter;
  const Vec3 at = match.Position(r.man), ball = match.Ball();
  float reach = kHeldReach_m;
  if (!r.held) {
    reach = Share(std::fabs(at.x - ball.x), kBesideTheBall_m, kWideOfTheBall_m, kReachFall) * kReachAcross_m;
    if (!match.Says(Reason::kSupportStillNeeded)) return true;
  }
  if (match.BodySaysGoOn()) return false;
  const float limit = reach + kReach_m;
  if (r.from_ball2 > limit * limit && !r.Ahead(at.x, ball.x, counter ? kBallAheadOfCounter_m : kBallAhead_m)) return true;
  if (!counter && match.Says(Reason::kPassWentShortBehindHim)) return true;
  if (match.Says(Reason::kPassStopsShortOfHim) || (!counter && match.Says(Reason::kLongPassHeIsNotRunningOnTo))) return true;
  return std::nullopt;
}

bool ACutBallToHisPlace(Runner& r) {
  Match& match = r.match;
  const Vec3 ball = match.Ball();
  const uint32_t first = (r.side ^ 1) * kTeamSize;
  for (uint32_t opponent = first; opponent < first + kTeamSize; ++opponent) {
    if (!match.IsOnThePitch(opponent) || !match.IsAnOutfielder(opponent)) continue;
    const Vec3 at = match.Position(opponent);
    const float x = ball.x - at.x, z = ball.z - at.z;
    if (kOnTheBall_m2 > z * z + x * x) continue;
    if (match.FramesToCutOut(opponent, kPassSpeed_mps) >= 0.0f) return true;
  }
  return false;
}

// Two seconds into the run the man on the ball is turned right away from him, from far off.
bool TooLongAwayFromATurnedMan(Runner& r) {
  Match& match = r.match;
  if (r.on_ball >= kPlayers || !(uint32_t(match.RunAge()) > uint32_t(match.Fps()) * uint32_t(kRunAge_s))) return false;
  if (IsFreeToGoOn(r) || match.TheRun() == runs::kCounter || r.held || match.Says(Reason::kCrossOnItsWay)) return false;
  const float kick = match.KickBearing(r.on_ball);
  const float to_place = match.Bearing(match.Ball(), match.ThinkPlace());
  if (!(TurnedBy(r, kick, to_place) > kFacingAway_deg) || !(r.from_ball2 > kFarFromBall_m2)) return false;
  return match.OpponentInCone(r.on_ball, to_place, kPressureCone_deg, kPressure_m, r.held) || r.from_ball2 > kVeryFar_m2;
}

// The man on the ball has turned from him: three of PES's rules, and from afar one more.
bool TurnedFrom(Runner& r) {
  Match& match = r.match;
  const bool counter = match.TheRun() == runs::kCounter;
  if (r.on_ball < kPlayers && uint32_t(match.RunAge()) > uint32_t(Frames(match, 1.0f)) && !counter && TurnedFromAfar(r)) return true;
  if (match.Says(Reason::kBallTurnedAwayBehindHim) || match.Says(Reason::kTheyGoDifferentWays) || match.Says(Reason::kBallTurnsBack)) return true;
  return !counter && std::fabs(match.Position(r.man).z - match.Ball().z) > kFarAcross_m;
}

// He is beyond the line: the offside line, or what the ball allows while his side's man is, or soon is, at it.
bool PastWhereTheBallWillBe(Runner& r) {
  constexpr int kThinksOfAPass = 2;  // OPEN
  Match& match = r.match;
  const int run = match.TheRun();
  if (run == runs::kPullAway || (uint32_t(run - runs::kSecondLine) <= 2 && r.think == kThinksOfAPass)) return false;
  const float margin = uint32_t(match.RunAge()) > uint32_t(Frames(match, kSettledAt_s)) ? kSettledMargin_m : kFreshMargin_m;
  const uint32_t ours = match.SidesManOnTheBall();
  const bool there_soon =
      ours < kPlayers && (ours == match.ManOnTheBall() || !(match.FramesUntilAtBall(ours) > float(uint32_t(match.Fps() * kBallSoon_s))));
  return there_soon ? match.IsBeyondTheLine(margin) : match.IsBeyondOffsideLine(margin);
}

// Four seconds into the run, short of the line's margin, and the man on the ball faces elsewhere.
bool TooLongWithAManTurnedAway(Runner& r) {
  Match& match = r.match;
  if (!(uint32_t(match.RunAge()) > uint32_t(match.Fps()) * kLongRun_s) || r.on_ball >= kPlayers) return false;
  if (IsFreeToGoOn(r) || !match.IsBeyondTheLine(kShortOfTheLine_m)) return false;
  const float to_him = Wrapped(match.BearingBetween(r.on_ball, r.man));
  const Vec3 at = match.Position(r.man), ball = match.Ball();
  const float x = at.x - ball.x, z = at.z - ball.z;
  const float share = Share(std::sqrt(z * z + x * x), kNearBall_m, kFarBall_m, kBearingFall);
  return AngleBetween(match.Facing(r.on_ball), to_him) > share * kBearingMore_deg + kBearingAllowed_deg;
}

// Where an order wants him no shorter of the line, and no way for the ball to his place.
bool ShortOfHisOrder(Runner& r) {
  constexpr int kKindOnTheLine = 8;  // OPEN
  constexpr uint32_t kThinksThatGoOn = 1u << 5 | 1u << 14 | 1u << 17 | 1u << 18 | 1u << 21 | 1u << 25;  // OPEN
  Match& match = r.match;
  if (match.TheRun() == runs::kCounter && uint32_t(match.RunAge()) <= uint32_t(match.Fps() * kCounterAlone_s) && !HasAMateBeside(r)) return false;
  const Order order = match.HisOrder();
  const bool short_of_it = order.kind == kKindOnTheLine && !match.IsBeyondOffsideLine(kShortOfOrder_m);
  if (r.held || (uint32_t(r.think) <= 25 && (kThinksThatGoOn >> r.think & 1)) || short_of_it || order.locks) return false;
  return match.Says(Reason::kNoWayToHisPlace);
}

}  // namespace pes::run_stop
