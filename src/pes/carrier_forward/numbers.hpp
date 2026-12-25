// Every number behind the pass forward. The values are PES 2021's; this is the one place to change them. Lengths in metres, angles in degrees, speeds
// in km/h, abilities on PES's scale.
#pragma once

namespace pes::carrier_forward {

struct Band {
  float from, to;
};

struct Numbers {
  int one_touch_pass_adds = 20;  // a man with One-touch Pass passes low as if he were so much better

  // Whom he considers at all.
  struct Worth {
    float nearest = 6, nearest_with_instruction = 3;  // INF: with the coach's instruction 6
    int team_instruction = 6;
    float farthest = 45;
    float from_attack = 115;     // turned from the attack; PES looks at one side only, surely by mistake
    float off_his_course = 30;   // from where he is going, but
    float course_to_side = 90;   // his course counts only up to here, and only to one side
  } worth;

  // To a mate's feet.
  struct Short {
    float off_course = 60;       // farther off his own course than this:
    float opponent_nearer_than = 6;  // only with an opponent so near,
    float off_course_distance = 15;  // and first time only so far
    float difficulty = 1;        // a pass harder than this only in danger
    // How open the mate must be (0 to 5), by the stage of the attack.
    int open_at_the_back = 2, open_across_at_the_back = 4, open_at_the_front = 2;
    int open_between = 3, open_back_between = 4, open_straight_between = 2;
    int open_near_own_goal = 4;
    float across = 60, back = 120, straight = 30;  // turned from the attack
    float near_own_goal = 30;
    // The strip behind the mate that must be free.
    float strip_always_within = 35;     // the mate is so near his own goal
    float strip_near_last_line = 10;    // the mate is so near the last line of opponents
    float strip_part = 0.25f, strip_least = 1.5f, strip_most = 6, strip_angle = 220, strip_ahead_s = 0.5f;
    // Unless he stands free in front of goal, no opponent may be so near the mate:
    float room_near_own_goal = 8, room_at_the_back = 5, room_else = 1.5f;  // the first: this opponent would be in range for a shot
    float at_the_back_within = 40;      // the mate is so near his own goal, while the attack is at stage 1
    float along_the_pitch = 35;         // no farther along the pitch than this
    float crowd_within = 7, crowd_within_in_front_of_goal = 3, crowd_ahead_s = 0.3f;
    int crowd = 3, crowd_in_own_half = 2;  // so many opponents there are too many
    // A mate nearer than this must be able to take it.
    float near = 15;
    float back_to_the_ball = 135;       // he looks away, and is marked by more than
    int marked_by = 2;
    float half_turned = 80, runs = 20;  // he looks to the side or away and runs, or is marked by
    int marked_closely_by = 4;
    // How far he may turn for the pass.
    float turned = 80, turned_first_time = 104, turned_with_time = 140;  // the last two for a near mate
    int low_pass_first_time = 70;       // over this
    float one_touch_any_side = 10;      // One-touch Pass: first time, nearer than this, from any side
    int style_at_once = 8;              // a mate of the playing style Classic No. 10 gets it before all others
  } to_feet;

  // Into the space ahead of a mate.
  struct Space {
    float nearest = 5, farthest = 20, farthest_behind = 15;
    float behind = 100;                 // turned from where he looks
    int open_enough = 4;                // behind him, a pass this open may go the whole way
    float turned = 80, turned_running = 60, turned_near = 135;
    float runs = 15, near = 10, near_first_time = 15;
    int low_pass_first_time = 75;       // over this
    // The mate must get there: no opponent within 5 m of the place, the mate 2 m nearer to it than any, and fewer than 3 of them within 10 m.
    float nobody_within = 5, nearer_by = 2, crowd_within = 10;
    int crowd = 3;
  } into_space;

  // A high ball, when nothing else is on and the attack is at stage 1 or 2.
  struct High {
    Band distance = {15, 25};
    float opponent = 10, opponent_more_when_far = 5;  // squared: PES compares a plain distance with it, so in play this never comes
    int room = 2;                       // the mate has more than this
  } high;

  float from_own_goal = 40;             // squared already: nobody passes so on his own goal line (6.3 m)
};

inline constexpr Numbers kPes;

}  // namespace pes::carrier_forward
