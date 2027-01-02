#pragma once

#include <cstdint>

namespace pes::tracked_point {

struct Numbers {
  uint32_t last_player = 21;
  int event = 24;                   // of the object's two records: which happening, OPEN
  int event_over = 4;               // at +0xB5AC: nothing new to take over
  int record_kind = 3;              // of a man's record at +0x1494
  uint32_t last_state = 42;
  uint64_t states = 7015829078784;  // bit mask of the man's states that count
  int first_deed = 1;
  uint32_t deeds = 5;               // kinds of deed, from first_deed, after which the tracking is dropped
  int deed_age = 3;                 // and only while fresher than this, in frames of the match
};

}  // namespace pes::tracked_point
