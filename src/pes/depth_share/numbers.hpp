// The number of the share of the pitch's length. PES's own value.
#pragma once

namespace pes::depth_share {

struct Numbers {
  float weight = 0.2f;  // the share is taken by it and divided by it again, which rounds as PES does
};

}  // namespace pes::depth_share
