// Every number behind what the man on the ball sees of his passes. The values are PES 2021's; this is the one place to change them. Lengths in
// metres, angles in degrees, speeds in km/h, abilities on PES's scale.
#pragma once

namespace pes::carrier_passes {

struct Band {
  float from, to;
};

struct Numbers {
  // How open a pass is: the opponent who leaves it the least room decides.
  struct Lane {
    float seen_to_side = 90;          // opponents farther round than this do not count
    Band looks_ahead_over = {1, 30};  // where the opponent will be when the ball leaves him: from the first distance on, in full from the second
    // Straight in the way: in a band along the pass, or so near to its line.
    float band_width = 5, band_starts_behind = 10, band_ends_before = 2;
    float line_nearer_than = 1, line_nearer_than_on_the_ground = 1.5f;  // the second while he slides or tackles (INF: his actions 51 and 52)
    float line_from = 1.5f;           // but not so close to the ball
    // Else: what he reaches by the time the ball comes by him, against how far he is from its line.
    float nearest_to_ball = 0.2f;     // from here on along the pass
    float own_width = 1;              // taken off both distances
    float reach_grows = 0.3f;         // times the square of the way of the ball
    float reach_at_most = 0.6f;       // times the way of the ball
    Band past_the_end = {45, 90};     // he stands behind the receiver: he counts by how far to the side of the line he is
    float percent = 100, no_opponent_near = 150;
    float openness[5] = {10, 40, 60, 100, 130};  // from so much room in percent on it counts as 1, 2, 3, 4, 5
  } lane;

  struct Way {
    float forward = 60, across = 110;  // turned from the attack: up to here
    float ahead = 60, side = 110;      // turned from where he looks
  } way;

  // What makes every pass of his harder: opponents then reach farther.
  struct Difficulty {
    Band ball_speed = {10, 60};       // he plays it first time: how fast it comes, squared,
    Band distance = {10, 30};         // times how far he has to play it,
    Band ball_turned = {90, 150};     // plus how much he sends it back where it came from
    float first_time = 2, with_one_touch_pass = 0.5f;
    int marked_by = 4;                // so many opponents around him (INF): his own speed counts
    Band own_speed = {16, 28};
    float in_a_run = 1.5f;
    Band turned = {60, 130};          // from where he looks
    float to_turn = 1.5f;
    Band ball_height = {0.1086859330534935f, 1};
    float with_any_low_pass = 0.7f, with_a_bad_low_pass = 0.3f;  // the second falls away
    Band low_pass = {80, 99};         // over these
    int team_instruction = 6;         // INF: with this one of the coach's every pass is played as with the best low pass
  } difficulty;

  // Who can get it at all.
  struct Receivers {
    float offside_ahead_s = 0.3f;
    int offside_men = 5;              // the line is the farthest forward of so many opponents nearest to their goal, without the goalkeeper, or the ball
    int off_the_pitch_part_of_s = 3;  // a third of a second ahead he would be off the pitch
  } receivers;

  // When the ball leaves him.
  struct Kick {
    float at_least_s = 0.2f;
    float ball_faster_than = 5;       // then: when the ball is nearest to him
    unsigned frames_at_most = 250;
  } kick;

  // Where a pass into space goes: ahead of the mate, away from the man on the ball.
  struct Space {
    float to_the_side = 45;           // turned off the attack by up to this much,
    Band farther = {0, 30};           // more the farther the mate is
    Band runs = {0, 20};              // how fast he runs that way
    float ahead = 8, ahead_in_a_run = 5;
    float part_of_the_way_near_the_box = 0.5f;  // beyond the edge of the box: only this part of the room before the next opponent or line (INF)
  } space;
};

inline constexpr Numbers kPes;

}  // namespace pes::carrier_passes
