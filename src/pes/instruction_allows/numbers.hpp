// The numbers of "do his instructions send him" (0x140607BC0); PES's values.
#pragma once

namespace pes::instruction_allows {

struct Numbers {
  int asked_ten = 10;
  int always = 6, with_a_mate = 3, on_his_own = 7;  // instructions, by 0x140A41B30's number; OPEN: their names
  int men = 11;
};

}  // namespace pes::instruction_allows
