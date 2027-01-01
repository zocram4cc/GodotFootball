// The numbers of 0x1405AA480: may a man start a run while the one with the ball is still back.
#pragma once

namespace pes::run_from_deep {

struct Numbers {
  float ahead_of_holder_m = -7.0f;  // 0x140A4C720's margin between the holder's x and his
  float he_deepest_share = 0.5f;    // of the half length, the way his team plays: no further than this
  float holder_share = 0.6000000238418579f;
  float last_argument_m = -10.0f;  // of 0x140A4C9A0
};

}  // namespace pes::run_from_deep
