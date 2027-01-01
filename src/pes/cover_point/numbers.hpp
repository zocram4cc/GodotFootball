// Where a covering man heads: between the place he can reach and where the carrier will be (0x14062EF30). Metres, seconds.
#pragma once

namespace pes::cover_point {

struct Numbers {
  float carrier_seconds = 0.8f;  // the carrier is looked so far ahead
  float all_carrier = 20, no_carrier = 30;  // from 0x140A62780's point: within the first wholly to the carrier, from the second not at all
};
inline constexpr Numbers kPes{};

}  // namespace pes::cover_point
