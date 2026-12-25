// What the man on the ball sets out to do: PES's rules for when each plan may start, how likely it is, and when it is over.
// Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::carrier_plan {

enum Plan { kNone = 0, kBreakthrough = 1, kMiddleShot = 2, kCurveShot = 3, kPassThrough = 4, kCross = 5, kLong = 6, kSideChange = 7, kShotPassFromGoal = 8, kBehindTheLine = 9 };
inline constexpr int kPlans = 10;

// PES's numbers for what a man has.
enum Skill { kLongRangeCurler = 7, kKnuckleShot = 8, kWeightedPass = 13, kPinpointCrossing = 14, kLowLoftedPass = 17, kDroppingShot = 33, kRisingShot = 34, kDoubleTouch = 37, kMiddleShooting = 39 };
enum ComStyle { kSpeedingBullet = 1, kMazingRun = 2, kEarlyCross = 3, kIncisiveRun = 4, kLongRanger = 5, kLongBallExpert = 6 };
enum Style { kCrossSpecialist = 7 };
struct Gifts {
  uint64_t skills = 0;
  uint32_t styles = 0, com_styles = 0;
  bool Has(Skill skill) const { return skills >> skill & 1; }
  bool Has(ComStyle style) const { return com_styles >> style & 1; }
  bool Has(Style style) const { return styles >> style & 1; }
};
struct Abilities {
  uint8_t dribbling = 0, finishing = 0, lofted_pass = 0, speed = 0, physical_contact = 0, kicking_power = 0;
};
struct Carrier {
  Gifts now;     // as he plays at the moment
  Gifts listed;  // as in the team's list. PES asks some of its questions of the one, some of the other
  Abilities can;
  int instruction_dribble = 0, instruction_pass = 0;  // INF
  int role = 0;                                       // INF
};

// The goal as he sees it.
struct GoalView {
  float distance = 0, angle = 0;
  int sector = 0;   // 0 straight in front, 1 and 2 to either side, 3 out wide
  int depth = 0;    // 0 close, 1 in shooting range, more farther
  bool any_sector = false;  // INF
  bool InRange() const { return distance >= 0 && depth <= 1 && (any_sector || sector < 3); }
  bool Close() const { return distance >= 0 && depth <= 0 && (any_sector || sector < 3); }
  bool InFront() const { return distance >= 0 && sector == 0 && (any_sector || depth < 3); }
};

struct Situation {
  GoalView goal;
  float up_the_pitch = 0;   // where he is, his side's direction being forward
  float box_line = 0;       // the front of the penalty area
  float turned_away = 0;    // from the goal
  int attack = 0;           // the stage of the attack, 1 to 4: 3 near the penalty area, 4 through
  bool team_flag = false;   // INF: the team's +0xB8A2, which stops some plans and starts others at once
};

int BreakthroughChance(const Carrier& he, const Numbers& n = kPes);
int MiddleShotChance(const Carrier& he, const Situation& at, const Numbers& n = kPes);
int CurveShotChance(const Carrier& he, const Numbers& n = kPes);
int CrossChance(const Carrier& he, const Numbers& n = kPes);
int LongChance(const Carrier& he, int pressed, const Numbers& n = kPes);

bool MayBreakThrough(const Situation& at, const Numbers& n = kPes);
bool MayLookForTheShot(const Situation& at, bool shot_is_blocked, const Numbers& n = kPes);
bool MayCurveIt(const Situation& at, bool on_his_side, const Numbers& n = kPes);
bool HasTheCurl(const Carrier& he);
bool MayPassThrough(const Situation& at, const Numbers& n = kPes);

struct EarlyCross {
  bool attack_runs = false;    // of the team's own
  bool wide_of_the_box = false;
  uint32_t clocks[2] = {};     // logic frames
  uint32_t limits[2] = {};
  bool may_all_the_same = false;
};
bool TooEarlyToCross(const Carrier& he, const Situation& at, const EarlyCross& cross);

// The draw decides: 0 to 99 from the moment's number between 0 and 1, the same for the same moment and plan. A plan starts if its chance is no less.
int Draw(float moment, float plan_seed);

}  // namespace pes::carrier_plan
