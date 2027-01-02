// Every number of the points a curve is cut into (0x140A750A0).
#pragma once

namespace pes::curve_points {

struct Numbers {
  int most_points = 20;
  float cut_from_m = 3.f;        // only a piece longer than this gets points between its ends
  float first_half = 0.5f;
  float step_m = 1.5f;           // the steps looked at along a piece
  float turn_deg = 2.f;          // a step becomes a point when the way to it leaves the piece's own way by more
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::curve_points
