// The numbers of "can the keeper clear it", to read and to tune. PES's own values. Lengths are metres on the pitch, angles degrees, times seconds.
// INF: what the number is for is read from how it is used, not known.
#pragma once
#include <cstdint>

namespace pes::save_reach {

struct Numbers {
  float busy_seconds = 1.5f;       // he must be free (PES's frame count in him) within this
  float near_squared = 64;         // m^2: the ball from him now, and from where the ball and he are when he is free
  float in_our_half = -5;          // m along our attack: the ball then at least this far back

  // The ball goes beyond the goal area's line, in the penalty area.
  float meets = 0.8f;              // m: running straight on, he is on the ball within the first second
  double crosses_seconds = 1.8;    // the ball crosses our line within this; double as PES's, so the 108th frame of 60 a second counts
  float before_the_line = 0.5f;    // m short of the goal line counts as over it
  float ball_radius = 0x1.bd2d76p-4f;  // 0.109 m
  float post_slack = 0.326057792f;   // 0.326 m, three ball radii
  float soon_far = 250;            // frames: with their first man later than this there is no hurry
  float their_slack = 0.4f;        // m beyond the goal line that the ball is still played for
  float facing_ball = 93;          // degrees off PES's bearing under which ...
  float at_the_line = 1.5f;        // m: ... the ball this near the goal line is taken
  int last_strike = 13;            // OPEN the kind of the ball's last event
  float low_over_line = 1;         // m beyond the goal line, in two seconds ...
  float high_over_line = 2;        // m: ... and above this height: he leaves it
  float reach_seconds = 1.1f;      // their first man sooner than this to a ball over the line
  float turned_to_goal = 45;       // degrees off PES's bearing: a mate facing so ...
  float mate_seconds = 1.6f;       // ... with their man later than this
  float wide_of_post = 0x1.bd2d76p-2f;  // 0.435 m: the ball in one second within the posts by this is dealt with
  float near_both = 9;             // m^2: he at the ball when their first man is

  // The ball short of that, in the penalty area or before it.
  float deep_from = 1.6f, deep_inside = 1.8f;  // m: beyond the box line plus the first, within its half width less the second
  float far_of_theirs_squared = 25;  // m^2
  float mate_to_come_seconds = 3;
  float no_time = 0.33000001f;     // seconds: their man sooner than this
  float some_time = 0.525f;        // seconds
  float turn_room_squared = 20.25f;  // m^2
  float there_squared = 16;        // m^2: the ball in a third of a second from him
  float clear_time = 0.1f;         // seconds their man must leave beyond his own motion's
  float low_ball = 0.5f;           // m: under it the answer is the other kind

  // The ball still short of the box.
  float nobody_seconds = 3.5f;     // their first man later than this
  float running_kmh = 8;

  // The ball outside the box.
  float free_way_squared = 25, out_of_reach_squared = 324;  // m^2 between their first man and the ball
  float keeper_seconds = 0.33000001f, latest_seconds = 3.9f, ordered_seconds = 3;
};

inline constexpr Numbers kPes{};

}  // namespace pes::save_reach
