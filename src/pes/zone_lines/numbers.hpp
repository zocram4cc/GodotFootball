// The numbers of the three zones' lines. PES's own values. Metres.
#pragma once

namespace pes::zone_lines {

struct Numbers {
  float pushed = -15, plain = -4;  // from the line 0x140687820 gives, towards our goal; `pushed` when the block's +0x138 is set (OPEN)
  float behind = 6;                // and no nearer than this behind the point 0x14063FDC0 gives (OPEN)
  float least_depth = -5;          // nor past this, up our attack from halfway
};

}  // namespace pes::zone_lines
