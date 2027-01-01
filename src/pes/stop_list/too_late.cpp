// Runs the ball will not wait for: the chance run, the pass that arrives too soon and the run to the back post.
#include <cmath>

#include "rules.hpp"

namespace pes::stop_list {
namespace {

constexpr int kChance = 0x1E;                          // the order of a chance run
constexpr int kKindToTheBackPost = 0x16;               // of the orders' kinds, OPEN
constexpr int kThinkWaiting = 2, kThinkKeeps = 0x13, kThinkBackPost = 0x19;  // of 0x140A580A0, OPEN

}  // namespace

// No unless he is on a chance run 0.6 s old, less than 7 m short of the offside line; with a man on the ball also less than 3 m short (the margin
// below is then 20 m, else 16 m); 22 m or more from the ball; and the ball not that margin or more short of the other side's line. Then over when he
// is past the offside line; else over when 0x140594A10 says yes (INF: he can still get it) and 0x140695110 says no (OPEN).
bool ChanceRunTooLate(Match& match) {
  constexpr float kRunAge_s = 0.6f, kShort_m = -7.0f, kShortWithAMan_m = -3.0f, kBallMargin_m = -16.0f, kBallMarginWithAMan_m = -20.0f;
  constexpr float kNear2 = 484.0f;
  if (match.State(match.Number()) != kChance) return false;
  if (uint32_t(match.RunAge()) < Frames(match, kRunAge_s)) return false;
  if (!match.IsBeyondOffsideLine(kShort_m)) return false;
  const float line = match.OffsideLine(match.Side() ^ 1);
  float margin = kBallMargin_m;
  if (match.ManOnTheBall() < kPlayers) {
    if (!match.IsBeyondOffsideLine(kShortWithAMan_m)) return false;
    margin = kBallMarginWithAMan_m;
  }
  const Vec3 at = match.Position(match.Man()), ball = match.Ball();
  if (kNear2 > Apart2(at, ball)) return false;
  if (IsFarther(match.Forward(), line, ball.x, margin)) return false;
  if (match.IsBeyondOffsideLine(0.0f)) return true;
  return match.CanStillGetIt() && !match.IsMarkedMan();
}

// No unless the ball's last event is a pass or a shot, he is not the man 0x140A62E40 names, another of his side has the ball, his think state is
// not 2 or 0x13, he is less than 4 m and more than 1.2 m short of the offside line or past those, and an opponent is within 5 m. Over when the pass
// has at least as many frames left as he needs to his place and 0.15 s more.
bool PassWillNotReachHim(Match& match) {
  constexpr float kShortOfTheLine_m = -4.0f, kJustShort_m = -1.2f, kOpponent_m = 5.0f, kMargin_s = 0.15f;
  if (!IsStrike(match.TouchKind())) return false;
  const uint32_t man = match.Man();
  if (match.EventsMan() == man) return false;
  const uint32_t passer = match.SidesManOnTheBall(match.Side());
  if (passer >= kPlayers || passer == man) return false;
  const int think = match.ThinkState(man);
  if (think == kThinkWaiting || think == kThinkKeeps) return false;
  if (!match.IsBeyondOffsideLine(kShortOfTheLine_m)) return false;
  if (match.IsBeyondOffsideLine(kJustShort_m)) return false;
  if (!match.OpponentsNearHim(kOpponent_m)) return false;
  const uint32_t left = match.FramesLeftOfPass(passer);
  match.FindPlace();
  const uint32_t needs = match.FramesToPlace();
  return left >= needs + Frames(match, kMargin_s);
}

// No unless his think state is 0x19 and his order's kind 0x16. Over when: 3 s into the run; or less than 5.5 m or more than 23 m from the ball; or
// more than 15 m across from it; or ahead of it; or more than 70° off the team's way as seen from him towards it; or nobody is the man the ball is
// for; or that man faces more than 90° away from him.
bool BackPostRunOver(Match& match) {
  constexpr float kRunAge_s = 3.0f, kNear2 = 30.25f, kFar2 = 529.0f, kAcross_m = 15.0f, kBallAside_deg = 70.0f, kTurnedAway_deg = 90.0f;
  const uint32_t man = match.Man();
  if (match.ThinkState(man) != kThinkBackPost) return false;
  if (match.OrderKind(match.Number()) != kKindToTheBackPost) return false;
  if (uint32_t(match.RunAge()) > Frames(match, kRunAge_s)) return true;
  const Vec3 at = match.Position(man), ball = match.Ball();
  const float apart2 = Apart2(at, ball), forward = match.Forward();
  if (kNear2 > apart2 || apart2 > kFar2) return true;
  if (std::fabs(at.z - ball.z) > kAcross_m || forward * at.x > forward * ball.x) return true;
  if (std::fabs(TurnFromTo(match.Heading(), match.Bearing(at, ball))) > kBallAside_deg) return true;
  const uint32_t target = match.SideTarget();
  if (target >= kPlayers) return true;
  const float to_him = match.BearingBetween(target, man);
  return std::fabs(TurnFromTo(match.Facing(target), to_him)) > kTurnedAway_deg;
}

}  // namespace pes::stop_list
