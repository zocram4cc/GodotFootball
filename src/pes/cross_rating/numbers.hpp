// The numbers of 0x14059A790: the mark from 0 to 100 for playing the ball into an area.
#pragma once

namespace pes::cross_rating {

struct Numbers {
  float ahead_s = 0.4000000059604645f;  // the receiver is taken where he will be after this
  int full = 100, opponents_one = 90, opponents_many = 85;  // an opponent or two in the area, or more than two
  float not_behind_m = 2.0f;            // an opponent this near the passer along x is not counted
  float on_the_line_m = 1.5f;           // one this near the area's middle across costs more
  int on_the_line = 5;
  float mates_line_slack_m = -3.0f;
  float mate_near_across_m = 12.0f;
  int crowd = 10, mate_running = 10;    // more than two mates on that side; one of them running
  int order_that_marks = 54;
  float cover_slack_m = -2.0f;
  int covered = 15;
  float lane_m = 3.0f;                  // handed to 0x140A4F720
  int lane_to_the_area = 5, lane_across = 10;
  float defender_passer_slack_m = 3.0f, defender_line_slack_m = -7.0f;
  float defender_far_across_m = 12.0f;  // from none at this to `defender` at the area's middle
  float defender = 10.0f;
};

}  // namespace pes::cross_rating
