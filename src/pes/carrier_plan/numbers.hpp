// Every number behind the plan of the man on the ball: what he sets out to do with it. The values are PES 2021's; this is the one place to change them.
// Lengths in metres, angles in degrees, times in seconds, chances in percent, abilities on PES's scale of 40 to 99.
#pragma once

namespace pes::carrier_plan {

// What an ability adds to a chance: nothing up to `from`, `most` at `from + over`, evenly in between.
struct Ability {
  float from = 70, over = 29, most = 0;
};

struct Numbers {
  // How sure he looks at the goal: the most he may be turned away from it to run at it or to look for the shot.
  float turned_from_goal = 60;

  // Past a man and at the goal. One of the four bases, the abilities on top.
  struct Breakthrough {
    float seed = 1100;              // each plan's draw has its own, see Draw()
    int from_attack = 3;            // from this stage of the attack on
    int instructed_strongly = 70;   // by the instruction +0x4C at 2 (INF)
    int double_touch = 70;          // the skill
    int instructed = 40;            // by the instruction at 1 (INF); counts before the playing styles
    int run_style = 20;             // the playing styles Speeding Bullet, Incisive Run or Mazing Run; they replace the bases of 70
    Ability dribbling = {70, 20, 15}, speed = {70, 20, 15}, physical_contact = {70, 20, 15};
    int highest = 70;
  } breakthrough;

  // Looking for the shot from outside.
  struct MiddleShot {
    float seed = 1200;
    int before_attack = 3;          // before this stage of the attack
    int shooter = 70;               // Long Ranger, or one of the skills Middle Shot, Knuckle Shot, Dropping Shot, Rising Shot
    int stage_2 = 40;               // the attack is at stage 2, or the team's flag +0xB8A2 is set (INF)
    Ability kicking_power = {70, 29, 15}, finishing = {70, 29, 15};
    int lowest = 5, highest = 80;
  } middle_shot;

  // Cutting in for the curled shot.
  struct CurveShot {
    float seed = 1300;
    int from_attack = 3;
    int incisive_run = 30, long_range_curler = 30;  // the playing style, the skill. Without either there is no curled shot
    Ability kicking_power = {70, 29, 10}, finishing = {70, 29, 10};
    int lowest = 5, highest = 70;
  } curve_shot;

  struct PassThrough {
    float before_the_box = 3;       // only up to here in front of the penalty area
  } pass_through;

  struct Cross {
    float seed = 1500;
    int crosser = 50;               // the style Cross Specialist, Early Cross or the skill Pinpoint Crossing, or the man's role +0x3C is 0 (INF)
    int instructed = 50, instructed_strongly = 70;  // by the instruction +0x54 at 1 and 2 (INF); they replace the base above
    Ability kicking_power = {70, 29, 20}, finishing = {70, 29, 20};
    int lowest = 40, highest = 80;
    float early_within_s[2] = {5, 10};  // of an attack, by its two clocks +0x30 and +0x2C (INF): who is no crosser does not cross that early
    float wider_when_kept = 8;      // he keeps to the plan in a crossing zone this much longer
  } cross;

  // The long ball.
  struct Long {
    float seed = 1600;
    int pressed[4] = {30, 30, 60, 80};  // by how hard he is pressed, from 1 (hardly) to 3 (hard). At 0 he does not think of it
    int long_ball_expert = 50, weighted_pass = 50, low_lofted_pass = 50;  // the playing style, two skills
    int instructed = 20, instructed_strongly = 20;  // by the instruction +0x54: from 1 on, and again from 2 on (INF)
    int weighted_pass_else = 10, low_lofted_pass_else = 10;  // all he has when his role +0x3C is not 0 (INF)
    Ability lofted_pass = {70, 29, 10};
  } long_ball;

  struct SideChange {
    float before_the_box = 5;
    float wide_part = 3;            // the ball is farther out than this part of half the pitch's width
  } side_change;

  // One touch at the goal from a mate's pass. All of it must hold; there is no draw.
  struct ShotPassFromGoal {
    float farther_than = 15;        // straight in front of the goal
    float nearer_than = 20, within_angle = 60;  // or from the side
    float passer_within = 17;       // of the goal
    float turned_from_goal = 80;
    float pass_against_goal = 60;   // between the way back to the passer and the way to the goal
    float slowest_ball_kmh = 15;
    float pass_off_him = 45;        // how far the ball may roll past him
  } shot_pass;

  // Which plan is asked first. The first that may start is his plan until it is over; with none he plays on as he sees fit.
  int order[9] = {9, 8, 2, 3, 1, 4, 5, 6, 7};
};

inline constexpr Numbers kPes;

}  // namespace pes::carrier_plan
