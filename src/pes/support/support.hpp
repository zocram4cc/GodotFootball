// Where mates offer themselves to the man on the ball: how far from him the one stands who is told to help, and what a place costs the others. Nothing here
// knows PES's memory; pes_adapter.cpp does.
#pragma once
#include "numbers.hpp"

namespace pes::support {

// Three numbers PES keeps with each player and reads for the man on the ball. INF: wishes for his mates' distance; what sets them is unknown.
struct Wishes {
  bool wish_0, wish_1, wish_2;
};

// Along the pitch in the team's frame.
struct Lines {
  float our_back_line, their_offside_line;
};

struct Coach {
  int support_range;  // 1 to 10
  bool long_pass;     // Build Up
};

struct Helper {
  Coach coach;
  Lines lines;
  float ball_x, ball_from_middle, ball_height;
  float from_attack;       // degrees between the way from the man on the ball to him and the way of the attack
  float from_own_goal;     // the same to the way back
  float box, box_side, touch_line;
  Wishes wishes;
  bool comes_close;
  bool in_play;
};
float HelpersDistance(const Helper& helper);

struct Place {
  Coach coach;
  Lines lines;
  Wishes wishes;
  bool counts_all;           // else only nearness to mates and to the man on the ball counts, and `all` is empty
  float mans_x;              // of the man who looks for a place, a moment from now
  float from_carrier_squared;
  bool keeps_far_place;      // INF: he may stay beyond wish 2's distance
  bool is_alone_for_tiki_taka;  // Tiki-Taka is on and no mate would be near him
  // From PES's map of the pitch, which holds for every place how near everybody is, 5 at most for each: all mates together, and two of them singly.
  float mates, himself, carrier;

  struct All {
    float ball_height;
    bool is_the_helper;
    float screened, screened_by_himself;  // mates between it and the ball
    float opponents, lanes;    // opponents near, and those who could cut out the pass
    bool is_centre_back;       // INF: and not the one sent up front
    bool counted_before;       // INF
    float from_carriers_look;  // degrees
  } all;
};
float CostOf(const Place& place);

}  // namespace pes::support
