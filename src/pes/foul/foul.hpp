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

// What else he looks at. "He" is the man who challenged; the box is the one the victim attacks.
struct Contact {
  bool in_the_box = false;
  bool in_the_face = false;    // INF; outside the box
  bool a_card_anyway = false;  // INF: a tackle of PES's kind 1
  bool stops_a_chance = false;
  bool he_played_the_ball = false, he_ran_into_him = false, he_went_for_the_man = false;  // INF, all three
  bool clean = false;             // PES's mark that the challenge was fair
  bool keeper_is_spared = false;  // he is a goalkeeper, in some states of the ball
  float from_behind = 0;          // degrees
  bool is_keeper = false, blocks = false, dives_61 = false;  // dives_61: PES's keeper action 61
  bool he_meant_it = false, victim_falls = false;
};

// The level some contacts have whatever the points say; kFair: none.
Level CertainLevel(const Contact& contact);
// No foul, whatever the points would say.
bool IsFair(const Contact& contact);
// He never played the ball: then only running into the man he went for is a foul, and only outside the box.
enum class OffTheBall { kNo, kFair, kFoul };
OffTheBall WithoutTheBall(const Contact& contact);

// A foul he was warned for in the last 45 minutes makes the next one worse.
inline constexpr unsigned kWarningLasts_min = 45;
uint8_t WithWarning(uint8_t points, uint8_t warned_points);

// The newest ball events, as far as the referee tells them apart by PES's numbers.
enum class BallEvent { kPlayed, kShot, kKeeper, kLoose, kOther };  // INF: the names; 1 to 4, 5, 6 and 7, 8 and 10 to 14
BallEvent BallEventOf(uint32_t pes_number);
struct Touch {
  BallEvent event = BallEvent::kOther;
  bool by_the_victim = false, by_his_side = false;  // his: of the man who challenged
};
struct BallStory {
  bool victim_had_it = false, victim_shot = false, his_right = false;  // his_right: the ball was his to play
};
BallStory StoryOf(const Contact& contact, const Touch& newest, const Touch& before);

struct Verdict {
  Level level = kFair;
  bool professional = false;  // he meant to bring down a man who no longer had the ball
};
Verdict AfterTheBall(Level level, const Contact& contact, const BallStory& story, bool ball_is_the_victims, bool long_without_ball);
Level InTheBox(const Verdict& verdict, const Contact& contact);
Level WithoutCards(Level level);

// PES's numbers for what the foul was, for its scenes and statistics.
enum class Kind : uint8_t { kContact = 0, kSlide = 1, kBlock = 2, kLunge = 3, kShoulder = 4, kKick = 5, kKeeper = 6, kFace = 7, kOffTheBall = 8 };

}  // namespace pes::foul
