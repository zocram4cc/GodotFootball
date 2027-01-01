// The numbers of the two searches, each PES's own (read from the program).
#pragma once
#include <cstdint>

namespace pes::chance_worth {

struct Numbers {
  // The place on the offside line (0x14059ED10).
  uint8_t certain = 100;             // the worth of a lane one of the ways in says yes to
  int last_lane = 32;                // the pitch's width is cut into lanes 0 to 32
  float kept_off_mate_m = 6.0f;      // across, from where the named team-mate is going
  float called_across_m = 7.0f;      // across, from the place the team has noted (OPEN what it is)
  float facing_within_deg = 45.0f;   // of where he faces, when the caller asks for it
  float nearest_start_m = 100.0f;    // a lane worth nothing must be nearer than this to be picked

  // The one man who goes (0x140603D00).
  int state_at_least = 4;            // of his state in the team (OPEN)
  float wide_of_box_m = 2.0f;        // he may stand this far outside the box's sides
  float short_of_box_m = 5.0f;       // and must be at least this far short of its front
  float ball_past_box_m = 5.5f;      // a ball this far inside the box must be near the middle
  float ball_from_him_across_m = 17.0f;
  float ahead_of_ball_m = -2.5f;     // "deeper by more than this": he must be 2.5 m further forward than the ball and the carrier
  float check_angle_beyond_m = 10.0f;  // this far from the ball across, he must also face away from it
  float facing_off_ball_deg = 110.0f;
  float reach_sq_m2 = 625.0f;        // 25 m to the ball, squared
  float reach_asked_sq_m2 = 1024.0f;  // 32 m, when the passer's side asks for him
  float same_lane_m = 8.0f;          // across: another runner this close and further forward is enough
  float further_than_ball_m = -3.0f;  // that runner counts unless the ball is this much deeper than him
  int most_past_ball = 2;            // team-mates past the ball
  float past_box_front_m = 1.5f;     // a team-mate counts as waiting in the box from this far past its front
  float waiting_across_m = 15.0f;    // and this near the middle
  int most_in_box = 2;
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::chance_worth
