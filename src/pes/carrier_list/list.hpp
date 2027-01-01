// The order in which the man on the ball looks at what he could do. No address of PES's here.
#pragma once
#include "../carrier_choice/choice.hpp"
#include "../carrier_plan/plan.hpp"
#include "numbers.hpp"

namespace pes::carrier_list {

using carrier_choice::Act;
using carrier_choice::Kind;

struct List {
  int count = 0;
  int kind[carrier_choice::kNothing] = {};
  bool Has(int which) const;
  void Add(int which);  // at the end, if it is not there yet
};

struct Moment {
  bool played_by_a_human = false, another_has_the_ball = false, is_goalkeeper = false;
  int plan = 0;
  bool in_front = false, in_range = false, close = false, out_wide = false;  // how he sees the goal
  bool holds_a_target = false;                                               // his plan has a place to go to first
  bool through_ball_is_found = false;
  bool goes_on = false;         // INF: he goes on with what he does
  bool before_the_box = false;  // by more than cut_back_until
  int attack = 0;               // its stage
  bool plays_long = false;      // INF: his team wants long balls, and he has the ball at his feet
  bool needs_a_way_out = false;  // his plan allows a cross and a safe pass
  bool forward_before_one_two = false;  // BetterPlay
  bool safe_pass_as_a_last_resort = false;  // BetterPlay
  bool shorter_if_not_long = false;  // BetterPlay: behind a long ball that finds no free man the shorter passes stand on his list
};
List OrderOf(const Moment& at);

struct Thinking {
  int kind;
  Act act;
  int frames_old, frames_with_ball;
  int team_level;  // 0 to 6
  bool played_by_a_human, has_a_dribble, near_a_line;
};
bool MayActOnIt(const Thinking& thought, int frames_a_second, const Numbers& numbers = kPes);

}  // namespace pes::carrier_list
