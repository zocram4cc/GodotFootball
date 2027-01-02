// Every number of "may he run onto a ball meant for the middle, deep" (PES's 0x140608F40). Values are PES2021.exe's.
#pragma once

namespace pes::run_into_the_middle {

struct Numbers {
  float middle_m = 10;                        // the ball is meant for a place so near the middle
  float deep_of_line_m = 15;                  // and no further than this short of the box's line (field +0x18)
  float line_slack_m = -5;                    // handed to 0x140A4C720 with their number of the analysis (INF)
  float off_attack_deg = 65;
  float nearest_squared_m2 = 100, farthest_squared_m2 = 324;  // he is 10 to 18 m from there
  float giver_faces_deg = 70;
  float cone_deg = 80, cone_m = 5;            // nobody in front of him (0x140A4E720)
  float opponent_cone_deg = 80, opponent_wide_m = 2;
};

inline constexpr Numbers kPes{};

}  // namespace pes::run_into_the_middle
