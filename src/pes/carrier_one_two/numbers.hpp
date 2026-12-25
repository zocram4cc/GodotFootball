// Every number of the one-two, with its meaning. PES's own; the place to change them. Metres, degrees and km/h.
#pragma once

namespace pes::carrier_one_two {

struct Numbers {
  // Can he himself run on after his pass?
  struct {
    int team_level = 2;               // at least: 0 to 6
    float beyond_box_line = 2;        // not farther up
    int position = 4;                 // midfield or attack, while the attack is not at the front yet
    float from_own_goal_squared = 1600;
    int runs_at_level[3] = {6, 5, 4}, runs[3] = {2, 2, 1};  // so many of the team at a time
    int attack_level = 3;             // -2 to 2 as 0 to 4; from here on, or in the middle or front of the attack, one more
    int most_runs = 2;
    float fast = 15, marks = 3, turned = 100;
    struct {
      float length = 15, angle = 60, width = 2;
    } ahead;                          // an opponent has to be there: the one he goes past
    float before_the_defence = 10;    // nearer to its line than this, but not beyond
  } runner;
  // Can this mate give it back?
  struct {
    float near = 15, near_turned = 110;
    float difficulty = 1, difficulty_near = 2;
    float at_the_front_squared = 36;  // so near a mate, in a team that builds up short: any way
    float turned = 120, turned_in_a_run = 80, runs = 15;
    // How far away he may be: 3 m to a distance that falls with the turn.
    float nearest = 3, farthest = 5, farthest_forward = 10, forward = 120, adds = 10, from = 60, to = 130, fall = 70;
    float back_to_the_ball = 120;
    float beside_the_attack = 20;     // not straight ahead of him
    int openness = 3;
  } mate;
};
inline constexpr Numbers kPes;

}  // namespace pes::carrier_one_two
