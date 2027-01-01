// The numbers of 0x1405A0F30: does the man with the ball run across a man's path. Read from PES's program.
#pragma once
#include <cstdint>

namespace pes::holder_across_path {

struct Numbers {
  int32_t state_out = 5;               // what 0x140A58320 says of the holder's input: neither this nor 0 (OPEN)
  float aim_m = 10.0f;                 // the holder's way, drawn this far toward 0x140A76240's point
  float heading_speed = 0.6944444f;    // 2.5 km/h in m/s
  float least_metres_an_hour = 4000.0f;  // the holder moves at 4 km/h or more
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::holder_across_path
