// The numbers of 0x140A6A660: a place by number around the pitch's edge.
#pragma once

namespace pes::stoppage_place {

struct Numbers {
  float beyond_x_m = 4.0f, short_z_m = 5.0f;  // place 22
  float inset_m = 0.5f;                       // the places 0x140A6B1F0 says yes to
  float row_places = 22.0f;                   // the rest are spread over +-(+0x44) by their number
};

}  // namespace pes::stoppage_place
