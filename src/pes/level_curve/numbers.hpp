// The shape of PES's table of values by level (0x140A603C0); the values themselves stay in PES's program.
#pragma once

namespace pes::level_curve {

struct Numbers {
  int curves = 34;
  int level_per_step = 100;  // a level counts in hundredths
  int last_step = 6;         // seven values to a curve
};

}  // namespace pes::level_curve
