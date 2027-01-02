// The numbers of the places of two men about a third. Values are PES's own; `turn` and `angle` of 0x141E5D4C0's record 0xBB are read there.
#pragma once

namespace pes::two_places {

struct Numbers {
  float more_m = 3;                       // farther from him when 0x14062FE40 says so
  float before_box_m = 10, past_box_m = 2;  // the turn to their goal comes in from so far before the area's line to so far past it
  float down_deg = 270;                   // the bearing the places are taken about
  float percent = 100;
};

}  // namespace pes::two_places
