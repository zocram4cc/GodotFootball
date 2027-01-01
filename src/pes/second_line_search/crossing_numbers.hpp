// The numbers of 0x1405A2850: does a mate's way cross mine with him there first?
#pragma once

namespace pes::second_line_search {

struct CrossingNumbers {
  float way_slack_m = 10.0f;        // handed to 0x1405976D0
  float least_parting_deg = 20.0f;  // our ways differ by at least this
  float line_slack_m = 7.0f;        // the crossing point is not past their line by more
  float most_to_crossing_m2 = 144.0f;
  float pace = 12.899999618530273f;  // handed to 0x14043C430; distances are divided by its answer
  float frames_part = 3.0f;          // the two times differ by at most a second's frames divided by this (PES compares seconds with frames)
  float long_ray_m = 100.0f;         // where our ways do not cross, both are drawn this long from me
  float beyond_the_way_m = 8.0f;     // and the crossing may lie this far past a man's own way
  float own_run_m = 5.0f;            // taken off the distance of a man whose run is his already
};

}  // namespace pes::second_line_search
