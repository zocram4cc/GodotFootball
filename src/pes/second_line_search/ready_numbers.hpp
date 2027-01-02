// The numbers of 0x140593290: is the side's man on the ball (or the one it plays through) ready?
#pragma once

namespace pes::second_line_search {

struct ReadyNumbers {
  float no_owner_near_m2 = 625.0f;  // with nobody on the ball: the analysis' number for him by his rank, at most this
  int no_owner_frames = 4;          // ... and this many frames after the latest event
  int flag_value_out = 21;          // byte 1 of 0x140A48910's record: this value, and
  int flag_first_out = 16;          // these three from here
  int flags_out = 3;
  int action_out = 7;               // his body's action
};

}  // namespace pes::second_line_search
