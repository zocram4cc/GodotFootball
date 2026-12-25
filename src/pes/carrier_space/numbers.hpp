// Every number of the pass into space, with its meaning. PES's own; the place to change them. Metres, degrees and km/h unless a name says otherwise.
#pragma once

namespace pes::carrier_space {

struct Numbers {
  // He goes on himself: the goal in range, the way to it free, and no opponent near the ball.
  struct {
    float lane = 20, lane_angle = 80, lane_width = 1;
    int opponent_ahead_ticks = 6;  // looked at a sixth of a second ahead
    float opponent_from_ball = 6;
  } goes_himself;
  float highest_ball = 1;       // while it is still coming to him
  float close_to_goal = 15;     // a place farther from the goal has to be behind the line of the defence
  int with_room = 2, with_openness = 2;  // a pass to the feet will do from here on (both 0 to 5 or 0 to 3)

  // Can the ball be played into the space of this mate?
  struct {
    float ahead_s = 0.3f;       // where he will be by then
    float from_box_line = 5;    // the goal is asked about only from here on
    float nearest = 6;          // to the place
    // Right beside him and going the same way.
    float beside_squared = 8, same_way = 45;
    float along = 20, along_and_across = 40;  // the mate from the ball
    float difficulty = 1;
    int wide_open = 4;
    float far = 20, turn = 90, turn_with_the_ball = 120;
    struct {
      float from_ball = 1, length = 5, angle = 30, width = 2;
    } start;                    // nobody where the ball sets out
    // Opponents where he runs to.
    struct {
      float turn_part = 2, turn_most = 20;  // looked at from the attack's direction, turned towards the place
      float near = 3, far = 15;             // from him along the pitch: how much of the next one counts
      float reach = 6, reach_adds = 4, reach_more = 2, reach_least = 3;
      float angle = 140;
      int ahead_ticks = 6;                  // a sixth of a second
      float from_ball_squared = 100, part_of_the_way = 0.5f;
      float outside = 1;                    // nearer to the ball's side than the mate, but for so much
      float turned = 90, runs_apart = 30;
      int first_ahead_ticks = 3;            // the one whose nearest man he is: a third of a second
      float outside_start = 1;
    } opponents;
  } mate;

  // Which mate.
  struct {
    int ahead_ticks = 4;  // a quarter of a second
    float alone_within = 3;
    float lane = 20, lane_angle = 90, lane_width = 3;
    float near = 15;                          // the place or the mate from him
    float runs_near = 10, runs = 14;          // so fast
    float runs_at_goal = 70, runs_across = 100;  // turned from the attack
    int seen_ahead_ticks = 3;
    float at_the_goal = 20;
  } choice;
};
inline constexpr Numbers kPes;

}  // namespace pes::carrier_space
