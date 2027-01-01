// Every number of the goalkeeper's choice of a mate, as PES has them.
#pragma once

#include <cstdint>

namespace pes::keeper_mate {

// The short pass (0x142132660).
struct ShortNumbers {
  uint32_t ball_ahead_fifth = 5;      // holding the ball, he measures from where it is a fifth of a second on
  uint32_t mate_ahead_third = 3;      // a mate is taken where he will be a third of a second on
  float nearest_squared = 25.f;       // m^2: a mate closer than 5 m is not passed to
  float farthest_squared = 1600.f;    // m^2: nor one beyond 40 m
  int32_t openness = 3;               // of 0..5, of the pass to his feet
  int32_t room = 2;                   // of 0..3, how free the mate stands
  int32_t room_in_play_3 = 3;         // the same while the match's play state is 3 (OPEN what it is)
  float facing_checked_within = 15.f; // m: a mate this near has to have his front to the keeper
  float front_deg = 90.f;             // degrees off the line to the keeper, for that
  float free_of_facing = 20.f;        // m: not yet holding the ball, nearer mates may face anywhere
  float turned_deg = 90.f;            // degrees he may be turned from the line of the pass
  float turned_holding_deg = 140.f;   // the same while the keeper holds the ball
  float behind_goal_line = 1.f;       // m past the goal line from which only mates one way are looked at
  float inside_touch_line = 1.f;      // m inside the touch line, for that
  float out_cone_deg = 80.f;          // degrees either side of that way
  int32_t style = 8;                  // a mate with this playing style (OPEN its name) is taken at once
};

// The long pass (0x142132020).
struct LongNumbers {
  float nearest_squared = 1225.f;  // m^2: a long pass goes 35 m or more
  float cone_deg = 80.f;           // degrees either side of the team's attack
  float lane_length = 6.f;         // m, of the lane that has to be clear ahead of him (0x14063DE20)
  float lane_angle = 30.f;         // degrees, its opening
  float lane_width = 2.f;          // m
  uint32_t lane_sixth = 6;         // a sixth of a second of the opponents' running
  int team_tactic = 2;             // which of the team's tactic toggles holds him to the two checks below (OPEN its name)
  float across = 0.25f;            // of twice the field's size at +4: how far across from him the mate may be
  float wide_slack = 3.f;          // m beyond the field's width at +0x14 from which he counts as out wide
  float higher = 5.f;              // m further up: a later mate replaces the choice
  float level = 10.f;              // m: nearer than this in depth, the better attribute decides
  int attribute = 49;              // of the player's list (OPEN its name)
  int attribute_better = 5;        // and by more than so many points
};

}  // namespace pes::keeper_mate
