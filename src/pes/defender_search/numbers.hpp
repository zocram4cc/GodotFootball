// The numbers of the two searches, as PES has them.
#pragma once
#include <cstdint>

namespace pes::defender_search {

struct Numbers {
  // Both searches look a tenth of a second ahead along a man's velocity (seconds).
  float ahead_s = 0.1f, rounding = 0.5f;

  // The point to cover (0x140697560).
  float shift_by_kind_0_and_1_m = 3.0f;  // the fifth argument 0 or 1: how far the point is moved along its angle
  float shift_by_kind_3_m = 5.0f;        // ... 3, when the caller asks for none
  float tiny = 1.1920928955078125e-07f;  // what "none" is
  float team_step_m = 2.5f;              // towards the team's heading for the man, under its three switches
  float shift_after_the_step_m = 1.0f;

  // Whether somebody stands in the carrier's way (0x140A51D50).
  float loose_ball_within_m2 = 100.0f;  // square metres: with nobody on the ball it has to be this near the man asked about
  int eager_attack_level = 3;           // from this attack level on, the defending team has more to say
  uint32_t settled_seconds = 5;         // ... then this much time has to have passed (0x140A74EC0)
  float faces_goal_deg = 85.0f;         // the man faces the way his team attacks, within this
  float radius_m = 6.0f, radius_more_m = 4.0f;  // a defender counts within 6 m, up to 10 m ...
  float radius_level_low = 2.0f, radius_level_high = 4.0f, radius_level_part = 0.5f;  // ... growing from the other team's level 2 to 4
  float straight_ahead_deg = 60.0f;     // a defender within this of the way blocks it
  float beside_deg = 90.0f;             // ... and within this only if he is close,
  float close_m2 = 4.0f;                // square metres: 2 m

  // Where the ball will be met, for a man going to a carrier (0x1405BEBD0).
  float along_carrier_deg = 35.0f;  // with motion 5: the ball already goes the way the carrier's move points, within this
  float turns_away_deg = 22.5f;     // the ball still goes another way than the move will take it, by more than this
  float lead_for_the_turn_m = 0.2f;  // then the ball of the move's last frame, led by up to this along the move
  float lead_along_m = 0.5f;        // ... else, going along with it, the point is led by this
  int move_parameter = 60;          // OPEN: the entry of 0x1437F4808 asked for; its float at +0x80 is the part of a move that must be done

  // Whether there is a man with the ball to go for (0x140A50E00).
  float carry_ahead_ticks60 = 12.0f, ticks_per_second = 60.0f;  // a fifth of a second
  float carry_speed_m2s = 0.6944444179534912f;  // handed to 0x140A6C6D0 divided by the frame rate; OPEN: what it does to the velocity
  float reach_part = 1.0f;                // OPEN: fourth argument of the sector test 0x140A8FF10
  float nearer_by_m2 = 0.64000004529953f;  // square metres: 0.8 m
  float ball_left_behind_m2 = 12.25f;      // 3.5 m from him
  float pressed_ball_left_m2 = 17.639997482299805f;  // 4.2 m, for a man who is pressing
};
inline constexpr Numbers kPes{};

}  // namespace pes::defender_search
