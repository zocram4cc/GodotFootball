// The numbers of 0x14062E240: which opponent a man takes for a place of the marking. Metres but where said.
#pragma once

namespace pes::mark_pick {

struct Numbers {
  float reach_full = 100.0f, reach_per_frame = 12.899999618530273f;  // full / (frames a second * this): metres a frame
  int tuning_record = 187;  // of 0x141E5D4C0: +0x38 score limit, +0x3C turn limit, +0x70 and +0x74 how far past the line
  float nobody_squared = 10000.0f, best_start = 200.0f;
  int told_to = 15;          // of 0x140A63950; OPEN: the instruction
  float kept_bonus = 2.0f;   // the man already his
  float close_m = 5.0f;      // a man this much past the bonus still counts as near
  float handover_m = 4.0f, handover_apart_m = 5.0f, handover_bonus = 4.0f;
  float both_close_m = 7.0f, both_close_bonus = 5.0f;
  float kept_time_share = 6.0f, time_share = 3.0f;  // of a second, in frames
  float ball_ahead_m = 10.0f;
  float turn_square_deg = 90.0f, turn_near_m = 2.0f;
  float full_deg = 360.0f, half_deg = 180.0f;
  float poor_penalty = 5.0f, busy_penalty = 15.0f;
  int free_state = 2, free_state_to = 3, free_state_also = 13;  // byte +1 of 0x140A48910's record
};

}  // namespace pes::mark_pick
