// Every number behind how hard a man can kick. The values are PES 2021's; this is the one place to change them. Speeds in km/h, angles in degrees,
// abilities on PES's scale. A `loss` is a part of the speed: 0.35 takes 35 % off. "Without momentum": he neither runs nor took 0.2 s over the kick.
#pragma once
#include "../bands.hpp"

namespace pes::kick_speed {

struct Numbers {
  float momentum_after_s = 0.2f;            // of his swing
  float punt_least = 30, punt_most = 120;   // the goalkeeper's punt has no other rule

  float comes_fast = 25;                    // the ball towards him, for the choice of the row
  float turned_from_target = 15;            // more, and a kick 22.5 degrees to the one side counts as one to the side

  // Kicking Power 40 to 99 as a share of all there is: straight up to 95.5, where the last 1/56 is spread over 95 to 99; then squared.
  struct Power {
    float settled_bonus = 5;                // points, for the time he took
    Band settled_s = {0.15f, 0.3f};
    float least = 40, most = 99, steep_until = 95.5f;
    Band below = {40, 96}, above = {95, 99};
    float share_above = 0.0178571343f, share_until = 0.982142866f;  // 1/56 and 55/56
  } power;

  // The instep: what a weak shot lacks of the most.
  struct Instep {
    float lacks = 25, lacks_without_momentum = 7.5f;
    Band of_most = {83.5999985f, 118}, of_most_without_momentum = {80.5f, 97.5f};  // only a hard kick lacks it
    Band gauge = {0.75f, 1};                // the last quarter of the gauge
    float made_good = 0.7f;                 //   gives a shot so much of it back
  } instep;

  // Kicks to the side are softer, and harder kicks lose more.
  struct Sideways {
    struct Loss {
      float worst, best;                    // the ball struck badly, and well
    };
    struct Momentum {
      Loss straight_across, across, slightly_across;  // 135, 90 and 45 degrees
      Loss of_speed;                        // times this
      Loss from;                            // speeds: no loss below
      float to;                             //   and all of it above
    };
    Momentum with = {{1, 0.95f}, {0.430000007f, 0.219999999f}, {0.310000002f, 0.119999997f}, {0.4f, 0.319999993f}, {63.3600006f, 65.1999969f}, 105};
    Momentum without = {{0.95f, 0.9f}, {0.49000001f, 0.330000013f}, {0.35f, 0.1f}, {0.35f, 0.2f}, {55, 78.9100037f}, 97.5f};
    Loss nearly_ahead = {0.1f, 0}, ahead = {0, 0}, backwards = {1, 1};
    Band farther_than_across = {90, 120}, farther_than_across_instep = {75, 105};
    float farther_than_across_loss = 0.2f;
    float stretched_loss = 0.1f, stretched_speed = -10;  // he only just reaches the ball: more loss, from a lower speed on

    // How well he strikes it, 0 to 1: a die and his power.
    int luck = 1501;                        // of 10,000
    float by_power = 0.85f;
    int shot_ahead_luck = 10001;            // shots straight ahead: the die alone
    float low_drive = 0.9f, low_drive_least = 0.1f;  // kind 73
    int pass_luck = 1001;
    float pass_by_power = 0.1f, pass_least = 0.8f;
    float luck_unit = 10000;
  } sideways;

  // With his weaker foot never harder than this, by Weak Foot Usage 0 to 3.
  struct WeakFoot {
    float most = 100, more = 20;
    Band usage = {0, 3};
  } weak_foot;

  // A ball that comes to him flies off faster.
  struct Incoming {
    float counts_ball = 0.97f, counts_most = 70;  // the ball's own speed, if it is more than the speed they meet with
    Band sent_back = {100, 160};            // the ball's course against where it is to go
    Band turned = {100, 150};               // the same for where he faces
    float more_even = 0.5f, more_even_row_1 = 0.55f, more_even_row_2 = 0.6f;
    float returned = 0.85f, least_share = 0.5f, own_part = 10, more_part = 5;
    Band heading = {40, 99};
    float header = 0.9f, header_luck = 0.05f, header_backwards = -0.1f, chest = -0.4f;
    int luck_sides = 1001;
    float luck_unit = 1000, header_least_share = 0.7f, header_more_share = 0.3f;
  } incoming;

  float bonus_2924 = 10;                    // INF, see Kick::unknown_2924
  Band bonus_2924_until = {110, 130};

  // He hits a coming ball full with the instep: half way from what he could to near the limit.
  struct Hammered {
    float gain_more_than = 3.5f;            // from the coming ball
    float limit = 122, limit_without_momentum = 118;
    float less_low = -2, less_middle = -4, less_high = -6;  // height bands 2, 4 and 6 on
    float scatter = 10;                     // below the limit, at the lowest Kicking Power
    int luck_sides = 1000;
    float luck_unit = 1000, share = 0.5f;
  } hammered;

  // Drives with the instep need a run-up towards the target.
  struct RunUp {
    struct Momentum {
      Band run, of_most;                    // his speed that way; only hard kicks lose
      float worst, best;                    // loss
    };
    Momentum with = {{5, 25}, {82.8000031f, 118}, 0.219999999f, 0.0900000036f}, without = {{-7, 10}, {81, 97.5f}, 0.15f, 0.1f};
    int luck_sides = 1000, luck_middle = 500;
    float luck_unit = 5000, by_power = 0.8f, least = 0.1f;
    float hammered = 0.3f;                  // of the loss is left
  } run_up;

  // An opponent on him, by Physical Contact, his against the opponent's.
  struct Opponent {
    Band of_most = {74.8000031f, 120};
    float loss = 0.170000002f;
    Band stronger_by = {-20, 20};
  } opponent;

  float header_most = 70, chest_most = 45;
};

inline constexpr Numbers kPes;

}  // namespace pes::kick_speed
