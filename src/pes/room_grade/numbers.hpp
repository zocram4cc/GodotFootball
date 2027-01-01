// The numbers of a man's room grade. PES's own values. Metres.
#pragma once

namespace pes::room_grade {

struct Numbers {
  float none = 1, full = 5;  // the nearest opponent from `none` to `full` away: 0 to 100
  float a_metre = 0.25f;     // share a metre between them
  float whole = 100;
};

}  // namespace pes::room_grade
