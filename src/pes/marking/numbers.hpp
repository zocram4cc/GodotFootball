// The numbers PES 2021 marks with, those of the pass itself and of handing a man over (0x140534A20, 0x1405346E0). Written in the program.
#pragma once

namespace pes::marking {

struct Numbers {
  int look_ahead_divides_second = 6;  // the opponents are ordered by where they are a sixth of a second on
  int throw_in_supporter_first = 10000;
  // Handing an opponent from one man to another waits, the shorter the better the man plays with the captain.
  float longest_wait_frames = 60;
  float full_wait_fit = 10, no_wait_fit = 50;  // the fit 0 to 99; above the second the change is at once
  int unrated_fit = 99;                        // no captain on the pitch

  // The back line's depth: the men of it so near the offside line, more the farther the ball is past it.
  float back_line_near = 6, back_line_near_more = 6, back_line_ball_past = 30;

  // Who needs a marker.
  float look_ahead_seconds = 0.1f;
  float wide_beyond_the_box = 4, both_sides = 2;  // metres from the ball to either side: the box's half width and so much, twice
  int kick_off_seconds = 15;                      // the start of a half
  float marked_adds_facing = 10;                  // degrees
  int pressers_enough = 3;
  float near_adds_angle = 50;                     // times how near he is (0x140529490)
  float near_marked = 0.7f, near_unmarked = 1;
  float left_from = 10, left_from_line = 8;       // metres from the man on the ball, and from our back line
  float in_his_view = 135;                        // degrees from the way he faces
  float before_the_box = 5;                       // m short of the box's line a wide man is taken

  // Handing back and pairing.
  float after_contact_seconds = 0.2f;             // a kick's ball still counts as in play between them
  float ball_in_the_air = 1;                      // m
  int fresh_frames = 3;                           // of the ball's last event
  float nearer_by = 3;                            // at a corner or free kick a man this much nearer is waited for
  int forward_seconds = 7, just_after_seconds = 3;  // since the ball changed: forwards and everybody reach farther
  float reach_more = 20, reach_a_little_more = 5;   // m
  int urgent_men = 3;                             // the nearest of ours reach farther for an urgent opponent
  float goal_kick_keeps = 7;                      // m in front of the formation place he keeps at a goal kick
  float on_top_of_him_squared = 0.48999998f;            // 0.7 m
  float steal_cooldown_seconds = 0.1f;

  // Who may mark at all: at a goal kick a man this close to his place in the formation stays there.
  float by_his_place = 5, by_his_place_marked = 7;  // m; the second for one who marked last time

  // At a set piece.
  float rated_last = 100;                         // off the aerial rating of one man of ours
  float farthest = 1e6f;                          // squared distance past which nobody is taken
  float man_out = 10000, held_back = 10000;       // added to the squared distance: a man with other work, and one of the best in the air
  float set_aside = 2500;                         // the same, smaller
  int best_held_back = 4;                         // of ours in the air
  float tight_marked = 100;                       // added to the rating of an opponent tight marking names
  int taker_place = 3;                            // the set piece's taker among their threats: fourth, or last
};
inline constexpr Numbers kPes;

}  // namespace pes::marking
