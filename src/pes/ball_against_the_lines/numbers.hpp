#pragma once

namespace pes::ball_against_the_lines {

struct Numbers {
  int excluded = 2, checks_second_line = 1;  // of the asker's state (+0x10) (OPEN)
  float past_line_m = 12.f, second_line_m = 0.f, near_line_m = 7.f;  // what 0x140A4C720 is asked with
  float way_deg = 70.f, way_more_m = 5.f;    // what 0x140A4FEA0 is asked about: to the line and 5 m more
  float deep_inside_m = 4.f;                 // m short of the field's +0x18
};

}  // namespace pes::ball_against_the_lines
