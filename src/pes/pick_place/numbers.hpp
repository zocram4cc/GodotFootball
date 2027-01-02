// The numbers of "which of the side's places is picked" (0x1405204D0); PES's values.
#pragma once

namespace pes::pick_place {

struct Numbers {
  int places = 11, nobody = 255;
  int least_of_the_first_group = 3;
  // Team +0x4C00 by place: PES's jump table puts 1 and 2 first, 3 to 6 second, 7 to 9 third. OPEN: what the numbers are.
  int first_group_to = 2, second_group_to = 6, third_group_to = 9;
};

}  // namespace pes::pick_place
