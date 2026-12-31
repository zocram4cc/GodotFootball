// The ball and his team-mates: what makes his run one too many.
#include "rules.hpp"

namespace pes::stop_list {
namespace {

constexpr int kChance = 0x1E;   // the order of a chance run
constexpr float kCrowded2 = 56.25f, kBallClear2 = 400.0f, kMateOnHim2 = 144.0f;  // 7.5 m, 20 m, 12 m
constexpr int kThinksOfAPass = 2;  // OPEN

float SignOf(float angle) { return 0.0f > angle ? -1.0f : 1.0f; }

bool IsStrike(int kind) { return (kind >= 1 && kind <= 3) || kind == 16; }  // a pass or a shot

}  // namespace

// Over: the ball is at their byline, he is beside it (6 m along, 7 m across), outside the goal area's width and past the penalty mark.
bool NextToTheBallOutWide(Match& match) {
  const float forward = match.Forward();
  const Vec3 ball = match.Ball();
  const Pitch pitch = match.ThePitch();
  constexpr float kShortOfTheGoalArea_m = 3.0f, kBesideAlong_m = 6.0f, kBesideAcross_m = 7.0f, kPastTheMark_m = 1.5f;
  if (pitch.goal_area_line - kShortOfTheGoalArea_m > forward * ball.x) return false;
  const Vec3 at = match.Position(match.Man());
  if (std::fabs(at.x - ball.x) > kBesideAlong_m || std::fabs(at.z - ball.z) > kBesideAcross_m) return false;
  if (pitch.goal_area_half_width > std::fabs(at.z)) return false;
  return pitch.penalty_mark + kPastTheMark_m <= at.x * forward;
}

// Over: the ball and he are both in PES's crossing area within 12 m of each other, he no more than 3 m past it, and the ball at the byline or past
// the penalty mark.
bool BallLevelWithHim(Match& match) {
  constexpr uint32_t kCrossArea = 1u << 12;
  constexpr float kNear2 = 144.0f, kPastTheBall_m = 3.0f;
  const float forward = match.Forward();
  const Pitch pitch = match.ThePitch();
  const Vec3 ball = match.Ball();
  if (!(match.AreaBits(ball.x, ball.z) & kCrossArea)) return false;
  const Vec3 at = match.Position(match.Man());
  if (!(match.AreaBits(at.x, at.z) & kCrossArea)) return false;
  if (Apart2(at, ball) > kNear2) return false;
  if (pitch.box_line > forward * ball.x) return false;
  if (IsFarther(forward, ball.x, at.x, kPastTheBall_m)) return false;
  if (match.BallAtTheByline()) return true;
  return !(pitch.penalty_mark > forward * ball.x);
}

// Over: his side's man on the ball has turned from him and from goal, sees nobody in the way, and a team-mate stands within 10 m in his view.
bool AnotherIsTheNearerChoice(Match& match) {
  constexpr float kTurnedFromHim_deg = 90.0f, kTurnedFromGoal_deg = 100.0f, kCone_deg = 100.0f, kConeReach_m = 5.0f, kInView_deg = 45.0f;
  constexpr float kMateNear2 = 100.0f;
  const uint32_t man = match.Man(), passer = match.SidesManOnTheBall(match.Side());
  if (passer >= kPlayers) return false;
  const float facing = match.Facing(passer);
  if (kTurnedFromHim_deg > std::fabs(TurnFromTo(facing, match.BearingBetween(passer, man)))) return false;
  const float goal = match.GoalBearing();
  if (kTurnedFromGoal_deg > std::fabs(Signed(goal - Wrapped(facing)))) return false;
  if (!match.OpponentInCone(passer, goal, kCone_deg, kConeReach_m)) return false;
  const uint32_t first = uint32_t(match.Side()) * kTeamSize;
  for (uint32_t mate = first; mate < first + kTeamSize; ++mate) {
    if (!match.IsOnThePitch(mate) || mate == man || mate == passer) continue;
    if (std::fabs(TurnFromTo(facing, match.BearingBetween(passer, mate))) > kInView_deg) continue;
    if (kMateNear2 >= match.DistanceSquared(passer, mate)) return true;
  }
  return false;
}

// Over: an opponent is within 7.5 m of him, the ball 20 m or farther, and a team-mate who can take part stands within 12 m.
bool TeamMateCrowdsHim(Match& match) {
  constexpr float kOnside_m = -7.0f;
  const uint32_t man = match.Man();
  Vec3 at = match.Position(man);
  if (!match.IsInTheFirstArea(at)) return false;
  uint32_t opponent = match.NearestOpponent();
  if (opponent >= kPlayers) {
    opponent = match.NearestOfOtherSide().player;
    if (opponent >= kPlayers) return false;
  }
  if (match.DistanceSquared(man, opponent) > kCrowded2) return false;
  const Vec3 ball = match.Ball();
  at = match.Position(man);
  if (Apart2(at, ball) >= kBallClear2) return false;
  if (!match.IsBeyondOffsideLine(kOnside_m) || match.ThinkState(man) != kThinksOfAPass) return false;
  const uint32_t first = uint32_t(match.Side()) * kTeamSize;
  for (uint32_t number = 0; number < kTeamSize; ++number) {
    const uint32_t mate = first + number;
    if (!match.IsOnThePitch(mate) || mate == man || !match.CanTakePart(mate)) continue;
    if (match.State(number) == kChance && match.ThinkState(mate) != 1) continue;
    const Vec3 other = match.Position(mate);
    if (kMateOnHim2 > Apart2(match.Position(man), other)) return true;
  }
  return false;
}

// Over: nobody has the ball, a pass or shot is on, he is 4 m or more from where he is taken, he runs to one side of his team's way (75° or more)
// and the ball goes to the other (45° to 135°), passing him or not reaching across yet.
bool PassGoesAcrossAway(Match& match) {
  constexpr float kAlreadyThere2 = 16.0f, kRunsAside_deg = 75.0f, kBallAsideFrom_deg = 45.0f, kBallAsideTo_deg = 135.0f, kStillAcross_m = 6.5f;
  if (match.ManOnTheBall() < kPlayers || !IsStrike(match.TouchKind())) return false;
  const uint32_t man = match.Man();
  Vec3 at = match.Position(man);
  const Vec3 aim = match.Aim(man);
  if (kAlreadyThere2 > Apart2(at, aim)) return false;
  const Vec3 next = match.NextPoint(man);
  const float way = match.Bearing(at, next);
  const float heading = match.Heading();
  const float turn = TurnFromTo(heading, way);
  if (kRunsAside_deg > std::fabs(turn)) return false;
  const Vec3 now = match.BallNow(), ball = match.Ball();
  const float ball_turn = TurnFromTo(heading, match.Bearing(now, ball));
  if (std::fabs(ball_turn) > kBallAsideTo_deg || kBallAsideFrom_deg > std::fabs(ball_turn)) return false;
  if (SignOf(turn) == SignOf(ball_turn)) return false;
  if (kStillAcross_m > std::fabs(ball.z - now.z)) return true;
  at = match.Position(man);
  return SignOf(now.z - at.z) != SignOf(ball.z - at.z);
}

}  // namespace pes::stop_list
