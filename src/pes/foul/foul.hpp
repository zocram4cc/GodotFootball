// How hard PES 2021's referee judges a contact: points for the angle, the speed and the kind of the challenge; their sum, and where it happened,
// say whether it is a foul and which card it earns. No luck and no referee's temper in it. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include <cstdint>

namespace pes::foul {

enum class Challenge { kOther, kStandingTackle, kSlide, kJostle };
enum class Tackle { kOther, kLunge, kShoulder };  // INF: what PES's kinds 2 and 3 look like
enum class Victim { kStandsUp, kStaggers, kFalls };

struct Approach {
  Challenge challenge = Challenge::kOther;
  Tackle tackle = Tackle::kOther;  // of a tackle
  bool is_tackle = false;          // PES marks some other actions as tackles too
  bool jostles_hard = false;
  Victim victim = Victim::kStandsUp;
  float from_behind = 0;  // degrees: 0 from the front, 180 from the back
};
// Only for a slide: how far his run is off the way to the victim, and off the victim's own.
struct SlideWay {
  float off_the_victim = 0, off_his_run = 0;  // degrees
};
uint8_t AnglePoints(const Approach& approach, const SlideWay& slide);

uint8_t SpeedPoints(float closing_kmh, bool victim_falls, bool jostle);

enum class Danger { kNone, kLight, kTackle, kHard, kReckless };  // a light one: a lunge or a shoulder
struct Action {
  Danger danger = Danger::kNone;
  Tackle tackle = Tackle::kOther;
  bool is_tackle = false;
  Victim victim = Victim::kStandsUp;
  bool stops_a_chance = false;  // the victim was past the last man, and it was meant or reckless
};
uint8_t ActionPoints(const Action& action);

// A light tackle on the man who last played the ball that goes past the ball, and then into the man.
uint8_t MissedBallPoints(float off_the_ball, float off_the_man, bool victim_falls);  // degrees
uint8_t WithFarBall(uint8_t points, float from_ball_m);                             // a shoulder where the ball is not

enum Level { kFair = 0, kFoul, kWarned, kYellow, kRed };
Level LevelOf(uint8_t points, bool in_the_box);

}  // namespace pes::foul
