// The numbers of the two places a man of a line is offered, to read and to tune. PES's own. Lengths are metres, angles degrees.
// INF: what the number is for is read from how it is used, not known.
#pragma once

namespace pes::offered_places {

struct Numbers {
  float slowest_mps = 0.6944444179534912f, percent = 100;
  float across_from = 32.7f, across_full = 22.5f;  // seconds per 100 m: the carrier's speed across from which the places shift
  float sine_degrees = 90;
  int settings = 187;                              // of 0x141E5D4C0
  int from_the_side = 2;                           // m kept inside the touch line
  float offside_percent = 65;                      // between two of the team's lines
  float behind_him = 3;                            // m
  float end_step = -5;                             // m: the end man of the middle line, further back
  int limited_line = 2, stepped_line = 1;          // OPEN which lines
};

inline constexpr Numbers kPes{};

}  // namespace pes::offered_places
