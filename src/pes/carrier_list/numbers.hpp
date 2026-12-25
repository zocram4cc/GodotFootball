// Every number behind the order in which the man on the ball thinks, and how long he needs. The values are PES 2021's; this is the one place to
// change them.
#pragma once

namespace pes::carrier_list {

inline constexpr int kLevels = 7;  // of a team, 0 the worst

struct Numbers {
  // How old a thought must be before he acts on it, in sixtieths of a second, by the level of his team.
  float pass_waits[kLevels] = {60, 40, 30, 20, 10, 0, 0};  // a pass or a clearance
  float dribble_waits[kLevels] = {40, 30, 20, 10, 5, 0, 0};
  float near_the_line = 3;  // metres: so near a line a dribble does not wait
  float cut_back_until = 3;  // metres before the box: a pass back into space is thought of before a cross up to here
};

inline constexpr Numbers kPes;

}  // namespace pes::carrier_list
