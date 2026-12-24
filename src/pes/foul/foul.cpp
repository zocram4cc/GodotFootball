// Every number is PES's (0x1405B7470, 0x143F738A0, 0x143FA8420, 0x1405B6D40, 0x143F71690), and the order of the sums too: another one rounds differently.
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

constexpr float kFairUpTo = 145;  // degrees from behind, if he played the ball
constexpr int kWarningCounts = 3;  // a third of the warned foul's points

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

Level CertainLevel(const Contact& c) {
  if (c.a_card_anyway) return c.stops_a_chance ? kRed : kYellow;
  return c.in_the_face ? kYellow : kFair;
}

bool IsFair(const Contact& c) {
  if (CertainLevel(c) != kFair) return false;
  if (c.is_keeper && c.keeper_is_spared) return true;
  return c.clean && (c.he_played_the_ball ? c.from_behind < kFairUpTo : c.he_ran_into_him);
}

OffTheBall WithoutTheBall(const Contact& c) {
  if (c.he_played_the_ball || c.in_the_face) return OffTheBall::kNo;
  return !c.in_the_box && c.he_ran_into_him && c.he_went_for_the_man ? OffTheBall::kFoul : OffTheBall::kFair;
}

uint8_t WithWarning(uint8_t points, uint8_t warned_points) { return uint8_t(points + warned_points / kWarningCounts); }

BallEvent BallEventOf(uint32_t pes_number) {
  switch (pes_number) {
    case 1: case 2: case 3: case 4: return BallEvent::kPlayed;
    case 5: return BallEvent::kShot;
    case 6: case 7: return BallEvent::kKeeper;
    case 8: case 10: case 11: case 12: case 13: case 14: return BallEvent::kLoose;
    default: return BallEvent::kOther;
  }
}

BallStory StoryOf(const Contact& c, const Touch& newest, const Touch& before) {
  BallStory story;
  switch (newest.event) {
    case BallEvent::kPlayed:
      story = {.victim_had_it = newest.by_the_victim, .his_right = c.is_keeper || (newest.by_the_victim && c.blocks)};
      break;
    case BallEvent::kShot:
      story = {.victim_had_it = newest.by_the_victim, .victim_shot = newest.by_the_victim, .his_right = c.is_keeper};
      break;
    case BallEvent::kKeeper: story.his_right = c.is_keeper && newest.by_his_side; break;
    case BallEvent::kLoose:
      story.his_right = newest.by_his_side && (c.blocks || c.dives_61);
      if (before.event == BallEvent::kPlayed || before.event == BallEvent::kShot) {
        story.victim_had_it = before.by_the_victim;
        story.victim_shot = before.by_the_victim && before.event == BallEvent::kShot;
        story.his_right |= c.is_keeper;
      }
      break;
    case BallEvent::kOther: break;
  }
  story.his_right |= story.victim_shot;  // after a shot, whoever runs into the shooter may
  return story;
}

Verdict AfterTheBall(Level level, const Contact& c, const BallStory& story, bool ball_is_the_victims, bool long_without_ball) {
  if ((ball_is_the_victims && !story.victim_had_it) || story.victim_shot) return {level};
  if (c.he_meant_it && c.victim_falls && long_without_ball) return {std::max(level, kYellow), true};
  return {story.victim_had_it ? std::max(level, kFoul) : level};
}

Level InTheBox(const Verdict& v, const Contact& c) {
  if (!c.in_the_box) return v.level;
  if (!c.victim_falls && !c.he_meant_it) return kFair;
  if (v.professional) return v.level;
  return c.stops_a_chance ? std::min(v.level, kYellow) : WithoutCards(v.level);  // the penalty is punishment enough
}

Level WithoutCards(Level level) { return level >= kYellow ? kFoul : level; }

}  // namespace pes::foul
