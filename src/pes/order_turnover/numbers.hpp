// The numbers of 0x1409F4DB0.
#pragma once

namespace pes::order_turnover {

struct Numbers {
  static constexpr int kBlockBytes = 0x874, kSlots = 24, kSlotBytes = 116;
  int kind_by_angle = 5, kind_by_angle_2 = 18;
  float aim_m = 5.0f;
  int action_that_keeps_its_target = 5;  // of the body
};

}  // namespace pes::order_turnover
