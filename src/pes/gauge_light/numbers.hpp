#pragma once

namespace pes::gauge_light {

struct Numbers {
  int entries = 22;     // a number of the object's from this on reads the first
  float full = 1.0f;    // below it the flag is set
};

}  // namespace pes::gauge_light
