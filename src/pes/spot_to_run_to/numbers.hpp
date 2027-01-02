#pragma once

#include <cstdint>

namespace pes::spot_to_run_to {

struct Numbers {
  uint8_t asked_below = 100;      // of the byte the caller hands in: from this on the answer is no (OPEN what it is)
  float first_ask_m = -5.f;       // what 0x140A4C9A0 is asked with (OPEN)
  float across_m = 5.5f;          // m: the spot is this near to where he is, across the pitch
  float ahead_deg = 65.f;         // degrees off the attack: a spot further off than this has to be
  float aside_m = 3.f;            // this near across
  float line_slack_m = -10.f;     // what 0x140A4C720 is asked with
  float straight_deg = 35.f;      // from the ball, spot and man both this straight ahead: no
  float behind_ball_m = 8.f;      // m he may be behind the ball's depth
  uint8_t rank_allowed = 2;       // of 0x140A714E0's list: a man ranked past this does not run
  float target_far_squared = 1024.f;  // m^2: 32 m of the ball
  float he_far_squared = 256.f;       // m^2: 16 m of the ball
  int opponents_asked = 4;        // the nearest ones, none may be nearer the spot than he is
  float way_deg = 40.f, way_m = 15.f;  // what 0x140A4E720 is asked about
  int kind = 2;                   // what 0x140A50250 is asked
};

}  // namespace pes::spot_to_run_to
