// Whether a run is over: PES's rule, in PES's order.
#include <cmath>

#include "numbers.hpp"
#include "parts.hpp"

namespace pes::run_stop {
namespace {

constexpr int kWordThatPlaysOn = 2;            // of the coach's words, OPEN which: the keeper's ball does not stop him
constexpr int kKindThatPlaysOn = 7;            // of the orders' kinds, OPEN which: the same
constexpr int kThinksAtHisPlace = 1, kThinksHeld = 6;
constexpr int kKindHeld = 10;
constexpr int kKindKicked = 4;                 // of the ball's events, INF a clearance
constexpr int kKindBehind = 1;                 // an order that ends once the ball is past him

// His own keeper has the ball in his hands and is not yet sending it out.
bool KeeperKeepsTheBall(Runner& r) {
  Match& match = r.match;
  if (match.CoachsWord() == kWordThatPlaysOn || match.HisOrder().kind == kKindThatPlaysOn) return false;
  const uint32_t keeper = match.Keeper();
  if (keeper >= kPlayers || !match.KeeperHoldsIt(keeper)) return false;
  const int motion = match.KickOf(keeper).motion;
  return motion != defence::kKeeperPunt && motion != defence::kKeeperThrowPass;
}

// He has arrived where his formation wants him, beyond the line.
bool ArrivedBeyondTheLine(Runner& r) {
  if (r.match.TheRun() == runs::kPullAway || r.think != kThinksAtHisPlace) return false;
  const Vec3 at = r.match.Position(r.man), place = r.match.ThinkPlace();
  const float x = at.x - place.x, z = at.z - place.z;
  return kThere_m > std::sqrt(z * z + x * x) && r.match.IsBeyondTheLine(kPastTheLine_m);
}

bool StruckAwayByTheOtherSide(Runner& r, int kind) {
  if (kind != kKindKicked || !(r.from_ball2 > kStruckFrom_m2)) return false;
  const uint32_t by = r.match.TouchBy();
  return (by >= 11 && by < kPlayers ? 1u : 0u) != r.side;
}

bool HoldsHim(Runner& r) {
  const Order order = r.match.HisOrder();
  return order.holds && (r.match.HasTheCoachsWord() || r.think == kThinksHeld || order.kind == kKindHeld);
}

bool OverForAKicker(Runner& r) {
  Match& match = r.match;
  if (match.Says(Reason::kAnotherFreeForTheKick)) return true;
  const Vec3 at = match.Position(r.man);
  if (r.Forward() * at.x > match.HalfLength() - kPastTheBox_m) return true;
  if (std::fabs(at.z - match.Ball().z) > kKickAcross_m) return true;
  return match.Says(Reason::kAnotherChanceRunOnHisSide) || match.Says(Reason::kAnotherChanceRunNearer);
}

bool OverOnTheWing(Runner& r) {
  constexpr int kKindThatMayGoFarther = 0x13;
  Match& match = r.match;
  const Vec3 at = match.Position(r.man), ball = match.Ball();
  if (match.HisOrder().kind != kKindThatMayGoFarther && std::fabs(at.z) > std::fabs(ball.z)) return true;
  return std::fabs(at.z) > match.HalfWidth() - kByTheTouchline_m;
}

}  // namespace

bool Stops(Match& match) {
  if (!match.IsOpenPlay() || !match.HisSideHasTheBall()) return true;
  const uint32_t man = match.Man();
  Runner r{.match = match, .man = man, .side = man >= 11 && man < kPlayers ? 1u : 0u, .on_ball = match.ManOnTheBall()};
  if (r.on_ball == man || match.Doing() == defence::kPassGet) return true;
  if (r.on_ball >= kPlayers) r.on_ball = match.PassedTo();
  if (KeeperKeepsTheBall(r)) return true;
  r.think = match.ThinkState();
  if (ArrivedBeyondTheLine(r)) return true;
  if (r.Forward() * match.Position(man).x > match.GoalAreaLine() + kDeep_m) return true;
  if (const auto answer = OnAPassToHim(r)) return *answer;
  if (r.on_ball < kPlayers) {
    if (const auto answer = WhileTheManOnTheBallPlays(r)) return *answer;
  }
  // Onside, and only just after what his think noted last.
  if (match.ManOnTheBall() < kPlayers && !match.IsBeyondOffsideLine(kOnside_m) &&
      int(std::fabs(float(match.Now() - match.ThinkTick()))) < Frames(match, kAfterHisThink_s))
    return false;
  if (match.Says(Reason::kAtTheGoalAreaLine)) return true;
  match.FindPlace();
  if (match.Says(Reason::kAnotherRunsThatDepth)) return true;

  const Vec3 at = match.Position(man), ball = match.Ball();
  const float x = at.x - ball.x, z = at.z - ball.z;
  r.from_ball2 = z * z + x * x;
  if (StruckAwayByTheOtherSide(r, match.LastTouch().kind)) return true;
  r.held = HoldsHim(r);
  if (const auto answer = FarFromTheBall(r)) return *answer;
  r.cut_off = ACutBallToHisPlace(r);
  if (TooLongAwayFromATurnedMan(r)) return true;
  if (!r.held && TurnedFrom(r)) return true;
  if (PastWhereTheBallWillBe(r) || match.Says(Reason::kDownOrHurt)) return true;
  if (TooLongWithAManTurnedAway(r)) return true;
  if (ShortOfHisOrder(r)) return true;
  if (match.Says(Reason::kPassWouldBeCutOut)) return true;
  if (IsAboutToBePlayedTo(r)) return true;
  if (AnyLastReason(match, r.held, r.cut_off)) return true;

  constexpr int kThinksKickOne = 0x12, kThinksKickTwo = 0x15, kThinksWide = 0x14;  // OPEN
  if ((r.think == kThinksKickOne || r.think == kThinksKickTwo) && OverForAKicker(r)) return true;
  if (r.think == kThinksWide && OverOnTheWing(r)) return true;
  if (!r.held && (match.Says(Reason::kPlaceOffTheCross) || match.Says(Reason::kNoAngleToBeFound) || match.Says(Reason::kBehindATeamMateOutWide))) return true;
  for (const Reason why : {Reason::kTeamMateStandsBetween, Reason::kCrossCannotReachHim, Reason::kPlaceAcrossTheGoal, Reason::kOverlapTakesTheRoom,
                           Reason::kTooCloseBeyondTheBall, Reason::kAnotherHasJustPlayedIt, Reason::kBackPostRunOver})
    if (match.Says(why)) return true;
  return match.HisOrder().kind == kKindBehind && r.Forward() * match.Ball().x > r.Forward() * match.Position(man).x;
}

}  // namespace pes::run_stop
