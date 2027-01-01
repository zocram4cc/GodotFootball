// Whether a man is the one his side's order names (PES's conditions). No address of PES's here.
#pragma once

namespace pes::named_by_order {

// The side whose order is looked up: the home side unless exactly one of the two flags says otherwise.
inline int SideOfOrder(int second_half_flag, int side_flag) {
  return !((side_flag == 0 && second_half_flag == 0) || (side_flag == 1 && second_half_flag == 1));
}

// He is not one of the two PES leaves out and the order names him.
inline bool Is(int man, int left_out_a, int left_out_b, int named, int his) {
  return man != left_out_a && man != left_out_b && named == his;
}

}  // namespace pes::named_by_order
