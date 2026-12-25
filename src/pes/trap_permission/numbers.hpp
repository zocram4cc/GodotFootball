// Every number of PES's program behind the question whether a man may take the ball now. The values are PES 2021's; this is the one place to change
// them. Those a patch can change lie in PES's file trap.o and come in as Tuning. Lengths in metres, angles in degrees, speeds in km/h, times in seconds
// unless the name says otherwise.
#pragma once
#include "../bands.hpp"

namespace pes::trap_permission {

struct Numbers {
  // Only the first few to the ball think of it.
  int soonest = 4, nearest = 2;  // one of so many by time, or by distance
  float soon_s = 0.1f;           // where the ball will be: PES looks so far ahead

  // The wait after somebody's touch.
  struct Wait {
    Band ball_winning = {40, 99};
    float reaction_s = 0.1f;     // more for the poorest at winning the ball; falls with its square
    float shot_from_height = 0.75f;  // INF: such a pass played from above this counts as a shot
    float fast_shot = 80;
    float after_own_pass = 3, after_own_touch = 2;  // times longer
  } wait;

  // His own side's shot at goal is let through.
  struct Shot {
    float beside_the_goal = 30, faster_than = 35;
  } shot;

  // Somebody else is already taking it.
  struct Other {
    float facing_apart = 45, contact_s = 0.2f;  // an opponent further from the ball, who faces the same way and needs longer than this, does not count
    int mate_ticks_sooner = 2;
    // A mate who is ordered to play it, unless he himself is clearly nearer.
    float near_the_ball = 5, near_later_squared = 25, clearing_mate_squared = 9;
  } other;

  // A loose ball that a mate is sent for.
  struct Mates {
    float hard_pass = 30;
    float looks_away = 110, in_its_way = 20;    // he has it behind him and stands in its way,
    float runs_to_it = 15;                      // or he runs straight to it
    float ball_height = 2.5f;
    float mate_near_squared = 25, he_is_there_squared = 2.25f, clearly_nearer_squared = 1;
    float rival_near = 5, he_is_near = 2, nearer_by = 0.5f, rival_near_later = 2;
  } mates;

  // The goalkeeper comes for it.
  struct Keeper {
    float comes_within_s = 0.5f;
    float inside_the_line = 1, inside_the_side = 1, inside_the_side_later = 1.5f;  // so far inside his penalty area
    float at_his_feet_s = 0.1f, at_his_feet_squared = 1, low = 0.3f;               // he takes a low ball he already has
  } keeper;

  // Off an opponent's feet.
  struct Feet {
    float behind_the_ball = 0.3f;   // he stands within this of the line from the opponent through the ball
    float of_his_touch = 0.4f, of_his_shot = 0.3f;  // how much of the time to his own touch the opponent needs to have the ball safely
    int ahead_percent = 25, opponent_ahead_percent = 75;  // of the time to the touch
    float same_way = 60, on_his_side = 85;
    float opponent_near = 1.5f;     // to where the ball will be
    float sees_him = 80, sees_him_sharply = 20, face_to_face = 145;
    float runs_to_it = 33.75f, runs_as_he_looks = 45, opponent_in_the_way = 45;
  } feet;
};

inline constexpr Numbers kPes;

}  // namespace pes::trap_permission
