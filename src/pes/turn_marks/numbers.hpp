// The numbers of the marks by how a body part is turned (0x140924DE0), read from PES's program. Angles as handed to 0x140A92C80.
#pragma once

namespace pes::turn_marks {

struct Numbers {
  int asked_second = 8;                          // the other question than 0
  float third_from = 190.0f, second_up_to = 170.0f;  // question 0: marks 3 and 2
  float one_up_to = 225.0f, nought_from = 150.0f;    // question 8: marks 1 and 0
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::turn_marks
