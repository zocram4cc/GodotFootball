// Every number is PES's (0x143F738A0, 0x143FA8420, 0x1405B6D40, 0x143F71690), and the order of the sums too: another one rounds differently.
#include "foul.hpp"

#include <algorithm>

namespace pes::foul {
namespace {

// 0 up to `from`, 1 from `to` on, a straight line between.
float Share(float value, float from, float to) {
  if (!(from < value)) return 0;
  return value < to ? (value - from) / (to - from) : 1;
}

constexpr float kAnglePoints = 40, kLungeAnglePoints = 20, kHardJostleAnglePoints = 2;
constexpr float kFromTheSide = 40, kFromBehind = 180, kSlideFromBehind = 160, kShoulderFrom = 150;
constexpr float kUnhurt = 0.7f, kShoulder = 0.5f;
constexpr float kSlideTurnsTo = 80, kPercent = 100;
constexpr float kOffTheVictim = 40, kFarOffTheVictim = 45, kSameRun = 35, kOtherRun = 45;

constexpr float kSpeedPoints = 30, kSlow_kmh = 2, kFast_kmh = 30;
constexpr uint8_t kFallAtLeast = 5;
constexpr int kJostleSlower = 20;

constexpr uint8_t kStaggerPoints = 5, kChancePoints = 30;
constexpr float kMissedPoints = 30, kPastTheBall = 22.5f, kFarPastTheBall = 45, kPastTheMan = 45, kFarPastTheMan = 60;
constexpr float kFarBallPoints = 20, kBallNear_m = 2, kBallFar_m = 3;

constexpr int kFoulFrom = 40, kFoulInTheBoxFrom = 60, kYellowFrom = 80, kRedFrom = 110;

// A slide from behind counts as one from the side if he runs the victim's way and not at him.
float SlideAngle(float from_behind, const SlideWay& way) {
  if (from_behind <= kSlideTurnsTo) return from_behind;
  const float past_him = Share(way.off_the_victim, kOffTheVictim, kFarOffTheVictim);
  const float same_run = way.off_his_run <= kSameRun ? 1 : way.off_his_run < kOtherRun ? (way.off_his_run - kOtherRun) / (kSameRun - kOtherRun) : 0;
  return from_behind + same_run * past_him * kPercent * (kSlideTurnsTo - from_behind) / kPercent;
}

}  // namespace

uint8_t AnglePoints(const Approach& a, const SlideWay& slide) {
  const bool lunge = a.is_tackle && a.tackle == Tackle::kLunge, shoulder = a.is_tackle && a.tackle == Tackle::kShoulder;
  float most = kAnglePoints, share;
  if (a.challenge == Challenge::kSlide) {
    share = Share(SlideAngle(a.from_behind, slide), kFromTheSide, kSlideFromBehind);
  } else if (a.challenge == Challenge::kJostle) {
    if (a.jostles_hard) most = kHardJostleAnglePoints;
    share = a.jostles_hard ? Share(a.from_behind, kFromTheSide, kFromBehind) : 0;
  } else {
    if (lunge) most = kLungeAnglePoints;
    share = Share(a.from_behind, shoulder ? kShoulderFrom : kFromTheSide, kFromBehind);
  }
  if (a.victim != Victim::kFalls) {
    if (a.victim != Victim::kStaggers || lunge) most *= kUnhurt;
    if (shoulder) most *= kShoulder;
  }
  return uint8_t(share * most);
}

uint8_t SpeedPoints(float closing_kmh, bool victim_falls, bool jostle) {
  uint8_t points = uint8_t(Share(closing_kmh, kSlow_kmh, kFast_kmh) * kSpeedPoints);
  if (victim_falls) points = std::max(points, kFallAtLeast);
  return jostle ? points / kJostleSlower : points;
}

uint8_t ActionPoints(const Action& a) {
  int points = 0, fall = 10;
  switch (a.danger) {
    case Danger::kReckless: points = 35, fall = 15; break;
    case Danger::kHard: points = 30, fall = 12; break;
    case Danger::kTackle: points = 25; break;
    case Danger::kLight: points = a.tackle == Tackle::kLunge ? 5 : 15, fall = 8; break;
    case Danger::kNone: break;
  }
  if (a.victim == Victim::kFalls) points += fall;
  else if (a.victim == Victim::kStaggers && !(a.is_tackle && a.tackle == Tackle::kShoulder)) points += kStaggerPoints;
  if (a.stops_a_chance) points += kChancePoints;
  return uint8_t(points);
}

uint8_t MissedBallPoints(float off_the_ball, float off_the_man, bool victim_falls) {
  uint8_t points = uint8_t(Share(off_the_ball, kPastTheBall, kFarPastTheBall) * kMissedPoints);
  if (!points) points = uint8_t(Share(off_the_man, kPastTheMan, kFarPastTheMan) * kMissedPoints);
  return victim_falls ? points : points / 2;
}

uint8_t WithFarBall(uint8_t points, float from_ball_m) { return uint8_t(Share(from_ball_m, kBallNear_m, kBallFar_m) * kFarBallPoints + float(points)); }

Level LevelOf(uint8_t points, bool in_the_box) {
  const int from = in_the_box ? kFoulInTheBoxFrom : kFoulFrom;
  if (points < from) return kFair;
  if (points < kYellowFrom) return points > from + (kYellowFrom - from) / 2 ? kWarned : kFoul;
  return points < kRedFrom ? kYellow : kRed;
}

}  // namespace pes::foul
