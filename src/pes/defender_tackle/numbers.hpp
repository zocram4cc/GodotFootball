// The numbers PES 2021 decides with whether a defender tackles or slides (0x140970E40 and 0x140971BA0 with what only they call). Metres, degrees and km/h
// unless the name says otherwise. Change one here and the defenders tackle differently: README.md says what each does. Four more stand in PES's
// tackle.json and trap.json and are read from there: check_SaftyRate_No_Cover, check_SaftyRate_Last_Line, freeMoveTackleMode, touchAfterSec_defenceKeep.
#pragma once

namespace pes::defender_tackle {

struct Numbers {
  // The standing tackle.
  struct Tackle {
    float own_touch_seconds = 1;             // so long after his own touch he does not tackle
    float looks_ahead_seconds = 0.05f;       // where both men will be
    float ball_height = 3;                   // at the place he would meet the ball
    // He is on another errand than pressing: the ball must come right to him.
    float ball_on_his_course = 22.5f, ball_near_squared = 9;
    int ball_ahead_divides_second = 4;       // the ball a quarter of a second on
    float ball_in_his_sight = 135, carrier_in_his_sight = 112.5f;
    float ball_at_the_carrier = 2;           // farther from the carrier's feet than this he does not tackle, but goes for the ball
    // The ball lies between the two and he is nearer: he takes it instead.
    float in_line = 0.8f, faces_the_ball = 90, ball_rolls_away = 90, ball_is_slow = 5;
    float through_the_man = 1;               // a loose ball behind the man, in a strip so wide to each side
    // From behind, by boldness 0 to 2.
    float is_behind = 135, straight_behind[3] = {45, 11.25f, 0}, straight_ahead = 25;
    // The last man, or one without cover.
    float cover_cone = 60, cover_within = 10, cover_turn = 0.75f, last_line_within = 10;
    int touch_is_fresh_divides_second = 9;   // so soon after a touch he may
    // The carrier is about to kick: his foot must be there in time. Seconds he may come late, by boldness.
    float near = 1, middle = 1.5f, late_seconds[3] = {0.075f, 0.1f, 0.125f};
    // Another one of ours.
    float mates_within_squared = 100, mate_much_nearer = 1.5f;
  } tackle;

  // When he needs no tackle.
  struct Unneeded {
    float head_on_faces = 20, head_on_turned = 160, head_on_within = 4;  // they run at each other: always allowed
    float same_way_until = 110, other_way_from = 160;                    // how far the two are turned to each other
    float carrier_stands = 3;
    float faces_the_place = 50, nearer_by = 1.75f, nearer_by_when_turned_adds = 1;
    float standing_carrier_squared = 1;                                  // a standing carrier must be so near the place
    int after_kick_frames = 4;
    float way_to_each_side = 1;                                          // somebody between him and the ball: no tackle
  } unneeded;

  // The slide. Boldness 0 to 3.
  struct Slide {
    float after_event11_seconds = 10;
    float is_tired = 30;                     // percent of his stamina: he slides rather than run
    int in_the_box = 3;                      // boldness to slide in our own box at all; there it counts as the next
    int in_the_box_counts = 2;
    float ball_height = 0.5f;
    int ball_ahead_frames = 10;
    float within = 4, within_per_boldness = 0.8f;
    float speed = 11, speed_of_the_careful_adds = 11;  // towards the ball
    float ball_ahead = 90, off_his_way = 90, he_has_left_squared = 1, sees_the_ball = 112.5f;
    float men_within_squared = 100;
    float opponent_at_the_ball_squared = 2.25f, opponent_faces_him = 60;  // whom only the boldest slides into
    float path_half_width = 1.5f, path_narrower_per_boldness = 0.2f, path_ahead = 1.2f, path_behind_adds = 0.5f;
    float loose_ball_opponent_squared = 4;   // 2 m
    float way_to_each_side = 1;              // nobody else may be in the strip between him and the ball
  } slide;
};
inline constexpr Numbers kPes;

}  // namespace pes::defender_tackle
