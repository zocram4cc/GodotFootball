// The numbers of the curve table of the man on the ball. PES's own values.
#pragma once

namespace pes::curve_best {

struct Numbers {
  float middle = 35, last = 70;  // a place t is entry t * scale + middle, held within the 71 entries
  float parts = 100;             // the step between two entries is taken in hundredths
  float whole = 1.1920929e-07f;    // a fraction above it rounds the first entry up
};

}  // namespace pes::curve_best
