// Every number behind the choice of the man on the ball between the things he could do now. The values are PES 2021's; this is the one place to
// change them. Lengths in metres, angles in degrees.
#pragma once

namespace pes::carrier_choice {

struct Numbers {
  // Clearing the ball although he could pass.
  struct Clear {
    // A mate counts as open to him if the pass goes this close to where he looks, or this far from the nearest opponent's side.
    float pass_angle = 135, pass_angle_in_own_box = 90;
    float near_opponent = 1.5f;       // an opponent farther than this does not count while he does certain things (INF: is tackling)
    float opponent_side = 90;         // an opponent counts this far to either side of the way to the ball
    float ball_in_the_air = 1;        // so high, and pressed: he clears it whatever pass there is,
    int but_not_with_open_mate = 5;   // unless a mate is this open
    int no_need_with_open_mate = 4;   // on the ground this is enough
    float opponent_as_near = 2;       // the nearest opponent is no farther than this behind the ball,
    float opponent_comes = 90;        // and turned no farther than this from the way to it (INF)
    int opponents_in_own_box = 2;     // so many close to him in his own box
    float keeper_behind_him = 90;     // a pass to his keeper farther round than this only once he has the ball
    int dribble_instead = 3;          // a dribble this good, about where he was going: he does not clear it
    float dribble_on_course = 60;
    int dribble_not_against = 2;      // unless so many opponents are near him
  } clear;

  // Passing back to safety once he is through on goal.
  struct BackPass {
    int through = 4;                  // the stage of the attack
    float is_back = 110;              // from the attacking direction
    float he_has_turned = 100;        // he faces away from his course by more than this
    float dribble_has_turned = 90;
  } back_pass;

  int no_return_s = 2;                // so long he does not pass straight back to the man he has it from

  // Giving up a dribble for a pass.
  struct Dribble {
    float lane_angle = 70, lane_reach = 3;  // how the way to the goal is looked at (INF)
    float opponents_within = 4;
    int opponents_seen_ahead = 20;    // INF: frames
    float ball_in_the_air = 1.5f;
    float turns_back = 130;           // the dribble goes this far off his course,
    int turns_back_against = 2;       // with so many opponents near him: rather the safe pass
  } dribble;
};

inline constexpr Numbers kPes;

}  // namespace pes::carrier_choice
