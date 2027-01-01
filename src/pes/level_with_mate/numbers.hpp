// The numbers of "may he go level beside the side's man of the moment" (0x140615770); PES's values.
#pragma once

namespace pes::level_with_mate {

struct Numbers {
  float mate_listed_m2 = 9.0f;  // the list figure of 0x140A63020's man
  float past_box_line_m = 1.0f, apart_across_m = 3.5f, from_middle_m = 10.0f, apart_along_m = 9.0f;
  float cone_deg = 140.0f, cone_reach_m = 10.0f;
  float figure_at_most = 100.0f;  // 0x1404C8EA0 between him and the mate
  float mate_turned_deg = 100.0f;
  float lane_m = 50.0f, lane_width_m = 4.0f;  // 0x140A4E720; OPEN: which is which
  float offside_margin_m = -3.5f;             // handed to 0x140A4C9A0; OPEN
  float other_figure_at_most = 16.0f;
  int asked_ten = 10;
  float near_his_mark_m = 2.0f;
};

}  // namespace pes::level_with_mate
