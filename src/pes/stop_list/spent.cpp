// Runs that have had their time: shut off, left too far behind, wide, called back, or of the second line.
#include <cmath>

#include "rules.hpp"

namespace pes::stop_list {
namespace {

constexpr int kSecondLine = 0x1D;        // the order of a second-line run
constexpr int kKindOfSecondLine = 8;     // of the orders' kinds, OPEN
constexpr int kTiki = 6;                 // of 0x140A63950, INF
constexpr int kStateOne = 1;             // of 0x140A62180, OPEN

}  // namespace

// No unless a ball to him would be cut off. Then over when: the man on the ball is 17 m or more across from him, his motion takes him 2 m or more
// off, facing 145° or more away from him and going 125° or more away from him, at 32.7 km/h or more, 100° or more off the team's way; and he is 9 m
// or more from the ball along the pitch.
bool DribblerSprintsAway(Match& match, bool cut_off) {
  constexpr float kAcross_m = 17.0f, kGoes2 = 4.0f, kFacesAway_deg = 145.0f, kGoesAway_deg = 125.0f, kSprint_km_h = 32.7f;
  constexpr float kOffTheWay_deg = 100.0f, kAlong_m = 9.0f;
  if (!cut_off) return false;
  const uint32_t passer = match.ManOnTheBall();
  if (passer >= kPlayers) return false;
  const uint32_t man = match.Man();
  const Vec3 at = match.Position(man), his = match.Position(passer);
  if (kAcross_m > std::fabs(at.z - his.z)) return false;
  const Vec3 aim = match.Aim(passer);
  if (kGoes2 > Apart2(his, aim)) return false;
  const float to_him = match.Bearing(his, at);
  if (kFacesAway_deg > std::fabs(TurnFromTo(match.Facing(passer), to_him))) return false;
  const float going = match.Bearing(his, aim);
  if (kGoesAway_deg > std::fabs(TurnFromTo(to_him, going))) return false;
  const float speed = Length(match.Velocity(passer));
  if (match.PerTickOf(kSprint_km_h) > speed) return false;
  if (kOffTheWay_deg > std::fabs(TurnFromTo(going, match.Heading()))) return false;
  return !(kAlong_m > std::fabs(at.x - match.Ball().x));
}

// No unless a ball to him would be cut off, 3 s into the run, he lies within 45° of the team's way as seen from the ball, runs and makes for a point
// 95° or more off that way, is past the offside line or less than 0.2 m short of it, and is 20 m or more from the ball. Then over when he is over
// 37 m from it, or nobody of his side is on it, or that man faces 65° or more away from him.
bool WaitedTooLongShutOff(Match& match, bool cut_off) {
  constexpr float kRunAge_s = 3.0f, kAsSeen_deg = 45.0f, kRunsOff_deg = 95.0f, kShortOfTheLine_m = 0.2f, kNear2 = 400.0f, kFar2 = 1369.0f;
  constexpr float kTurnedAway_deg = 65.0f;
  if (!cut_off) return false;
  if (uint32_t(match.RunAge()) < Frames(match, kRunAge_s)) return false;
  const uint32_t man = match.Man();
  const Vec3 at = match.Position(man), ball = match.Ball();
  const float heading = match.Heading();
  if (std::fabs(TurnFromTo(heading, match.Bearing(ball, at))) > kAsSeen_deg) return false;
  if (kRunsOff_deg > std::fabs(TurnFromTo(heading, match.Course(man)))) return false;
  if (kRunsOff_deg > std::fabs(TurnFromTo(heading, match.Bearing(at, match.TargetPoint(man))))) return false;
  if (!match.IsBeyondOffsideLine(kShortOfTheLine_m)) return false;
  const float apart2 = Apart2(at, ball);
  if (kNear2 > apart2) return false;
  if (apart2 > kFar2) return true;
  const uint32_t passer = match.SidesManOnTheBall(match.Side());
  if (passer >= kPlayers) return true;
  const float to_him = match.BearingBetween(passer, man);
  return !(kTurnedAway_deg > std::fabs(TurnFromTo(match.Facing(passer), to_him)));
}

// Never over on a PES pitch. PES asks which area the ball is in and a state of his side (no unless the state is 1 or the area 0), waits 2.5 s of the
// run, and then compares his distance from the ball in metres with 38 squared.
bool TooFarFromTheBall(Match& match) {
  constexpr float kRunAge_s = 2.5f, kFar = 1444.0f;
  const bool first_area = match.IsInTheFirstArea(match.Ball());
  if (match.SideState() != kStateOne && !first_area) return false;
  if (uint32_t(match.RunAge()) < Frames(match, kRunAge_s)) return false;
  return !(kFar > std::sqrt(Apart2(match.Position(match.Man()), match.Ball())));
}

// No unless the ball is past a line 5 m short of the box line and his motion takes him as wide as 3 to 6 m inside the box's width or wider (3 m at
// that line, 6 m from 2 m past the box line on). Then over when he is 18 m or more across from the ball.
bool RunningWideOfTheBox(Match& match) {
  constexpr float kShortOfTheBox_m = 5.0f, kPastTheBox_m = 2.0f, kInside_m = 3.0f, kMoreInside_m = 3.0f, kAcross_m = 18.0f;
  const Pitch pitch = match.ThePitch();
  const Vec3 ball = match.Ball();
  const float from = pitch.box_line - kShortOfTheBox_m, along = match.Forward() * ball.x;
  if (from > along) return false;
  const float to = pitch.box_line + kPastTheBox_m;
  float share = 0.0f;
  if (from < along) share = along < to ? (along - from) / (to - from) : 1.0f;
  const uint32_t man = match.Man();
  const Vec3 aim = match.Aim(man);
  if (pitch.box_half_width - (share * kMoreInside_m + kInside_m) > std::fabs(aim.z)) return false;
  return !(kAcross_m > std::fabs(ball.z - match.Position(man).z));
}

// Over when: his side plays that tactic, its man on the ball faces 90° or more away from him, and he is from 24 to 32 m from the ball.
bool TikiTakaCallsHimBack(Match& match) {
  constexpr float kFar2 = 1024.0f, kNear2 = 576.0f, kTurnedAway_deg = 90.0f;
  if (!match.SideHasTactic(kTiki)) return false;
  const uint32_t passer = match.SidesManOnTheBall(match.Side());
  if (passer >= kPlayers) return false;
  const Vec3 at = match.Position(match.Man());
  const float apart2 = Apart2(at, match.Ball());
  if (apart2 > kFar2) return false;
  const Vec3 his = match.Position(passer);
  const float facing = match.Facing(passer);
  if (kTurnedAway_deg > std::fabs(TurnFromTo(facing, match.Bearing(his, at)))) return false;
  return !(kNear2 > apart2);
}

// No before 1 s of the run; no when 0x140A50250 counts above 0 and 0x140A64030 says yes; no unless he is on a second-line run. Over when he is more
// than 8 m ahead of the ball and makes for a point within 45° of the line from the ball to him. Else no unless he is more than 13 m ahead of it and
// 5 m or more short of the offside line; then over when an opponent is in the 70°, 20 m cone or the 170°, 2.5 m one towards the team's way.
bool SecondLineRunSpent(Match& match) {
  constexpr float kRunAge_s = 1.0f, kAhead_m = 8.0f, kAlongTheLine_deg = 45.0f, kFarAhead_m = 13.0f, kShortOfTheLine_m = -5.0f;
  constexpr float kLongCone_deg = 70.0f, kLongReach_m = 20.0f, kWideCone_deg = 170.0f, kShortReach_m = 2.5f;
  if (uint32_t(match.RunAge()) < Frames(match, kRunAge_s)) return false;
  const int count = match.SideCount();
  const bool says = match.ChecksSecondLine();
  if (count > 0 && says) return false;
  if (match.State(match.Number()) != kSecondLine) return false;
  const uint32_t man = match.Man();
  const Vec3 at = match.Position(man), ball = match.Ball();
  const float forward = match.Forward();
  if (IsFarther(forward, ball.x, at.x, kAhead_m)) {
    const float going = match.Bearing(at, match.TargetPoint(man));
    if (kAlongTheLine_deg > std::fabs(TurnFromTo(going, match.Bearing(ball, at)))) return true;
  }
  if (!IsFarther(forward, ball.x, at.x, kFarAhead_m)) return false;
  if (match.IsBeyondOffsideLine(kShortOfTheLine_m)) return false;
  const float heading = match.Heading();
  return match.OpponentInCone(man, heading, kLongCone_deg, kLongReach_m) || match.OpponentInCone(man, heading, kWideCone_deg, kShortReach_m);
}

// No unless he is on a second-line run of order kind 8. Over at once when the ball is less than 10 m short of the other side's line, or past it, and
// he lies more than 90° off the team's way as seen from the ball. Else no before 0.7 s of the run or 8.5 m or more short of the offside line; then
// over when 0x140A4EAF0 finds somebody in the 30°, 20 m cone towards the next point of his way.
bool SecondLineRunPastTheLine(Match& match) {
  constexpr float kBallShort_m = -10.0f, kBehind_deg = 90.0f, kRunAge_s = 0.7f, kShortOfTheLine_m = -8.5f, kCone_deg = 30.0f, kReach_m = 20.0f;
  if (match.State(match.Number()) != kSecondLine || match.OrderKind(match.Number()) != kKindOfSecondLine) return false;
  const uint32_t man = match.Man();
  const Vec3 at = match.Position(man), ball = match.Ball();
  if (IsFarther(match.Forward(), match.LineOf(match.Side() ^ 1), ball.x, kBallShort_m) &&
      std::fabs(TurnFromTo(match.Heading(), match.Bearing(ball, at))) > kBehind_deg)
    return true;
  if (uint32_t(match.RunAge()) < Frames(match, kRunAge_s)) return false;
  if (!match.IsBeyondOffsideLine(kShortOfTheLine_m)) return false;
  return match.AnotherInCone(man, match.Bearing(at, match.NextPoint(man)), kCone_deg, kReach_m);
}

}  // namespace pes::stop_list
