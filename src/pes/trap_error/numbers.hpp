// Every number behind the error of a first touch. The values are PES 2021's; this is the one place to change them. Speeds in km/h, angles in degrees,
// heights in metres. "Control" is how well he controls the ball, 0 to 1.
#pragma once
#include "../bands.hpp"

namespace pes::trap_error {

struct Numbers {
  // How well he controls the ball.
  struct Control {
    Band ball_control = {40, 99};       // the ability at which control is 0 and 1
    Band weak_foot_accuracy = {0, 3};   // PES's 0 to 3, shown as 1 to 4
  } control;

  // A ball that is in the air is harder in every way.
  struct InTheAir {
    float above = 0.1630289f;
    float rises_or_falls = 1.5f;
  } in_the_air;

  // The ball goes off to one side.
  struct Aside {
    float at_most = 5, at_most_in_the_air = 10;
    // So much more when it comes too fast for him, all of it when it is `over` faster than that.
    float more = 10, more_in_the_air = 15;
    float too_fast = 15, too_fast_with_control = 20;  // the second times control squared
    float over = 35;
    float at_most_ever = 180, at_most_with_motion_3438 = 15;
  } aside;

  // A ball he has to brake harder than he can springs off him.
  struct Bounce {
    float brakes = 55;                  // the best man, of a ball that comes towards him while he stands
    float less_without_control = 20;
    float from_behind = 30;             // the ball runs the way he looks: he can brake it so much less
    float his_speed = 0.25f;            // and so much less of his own speed
    float control_makes_good = 0.5f;    // of these two
    float pressed_s = 0.5f, control_when_pressed = 0.3f;  // so soon after the last touch he has so much less control
    float on_the_ground = 0.3f;         // so much of it counts for a ball on the ground
    float up = 0.7f, up_at_most = 15;   // so much of it lifts the ball for certain, the rest by chance
    float rising_counts = 0.9f;         // a ball that leaves him upwards leaves so much less for that chance
    float played_down = -5;             // a ball he plays down faster than this only goes down faster
    float low_ball = 0.21737187f;       // up to here the ball rises at the cost of its pace,
    float keeps_of_its_pace = 0.8f;     // but keeps this much of it
  } bounce;

  // It goes a little farther than he wants.
  struct Pace {
    float always = 2, his_speed_over = 10;  // the most of it; a tenth of his speed more
    float lifted = 1.2f;                // when he lifts the ball: that much more, and in the direction it goes
    float without_sombrero = 0.5f;      // and a man without the Sombrero skill counts as half without control at least
  } pace;

  // A ball that comes from behind and leaves him slower and roughly the way it came keeps some of its pace.
  struct KeepsItsPace {
    float comes_within = 80, leaves_within = 90;
    float motion_turns_less_than = 50;
    float most = 0.8f, most_varies = 0.1f, least = 0.2f;  // of what it lost
    float turned_from = 90, when_turned = 0.25f;          // more turned than this from where he looked: so much of it only
  } keeps_its_pace;

  // Without the Sombrero skill lifting the ball sometimes fails altogether.
  struct FailedLift {
    float chance = 0.3f;                // without control; less with its square
    float height_from = 0.5f, height_more = 0.19999999f;
    float length_from = 0.5f, length_more = 0.79999995f;
  } failed_lift;
};

inline constexpr Numbers kPes;

}  // namespace pes::trap_error
