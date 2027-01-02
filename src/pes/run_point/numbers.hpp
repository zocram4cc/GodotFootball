#pragma once

namespace pes::run_point {

struct Numbers {
  // Squared metres to the point that count as near: where 0x140A4F1E0 says no, and where it says yes; and the most that is taken at all.
  float near_m2 = 676.0f, near_zoned_m2 = 400.0f, most_m2 = 324.0f;
  float turned_degrees = 70.0f, ahead_degrees = 22.0f;
  float level_m = 7.0f;            // across from the point
  float ball_inside_m = 2.0f;      // of the field's +0x1C
  float ball_across_m = 18.0f;     // the ball from him across
  float past_line_m = 8.5f;        // 0x140A4C720's margin, and the point from his place across
};

}  // namespace pes::run_point
