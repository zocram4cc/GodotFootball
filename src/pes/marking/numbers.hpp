// The numbers PES 2021 marks with, those of the pass itself and of handing a man over (0x140534A20, 0x1405346E0). Written in the program.
#pragma once

namespace pes::marking {

struct Numbers {
  int look_ahead_divides_second = 6;  // the opponents are ordered by where they are a sixth of a second on
  int throw_in_supporter_first = 10000;
  // Handing an opponent from one man to another waits, the shorter the better the man plays with the captain.
  float longest_wait_frames = 60;
  float full_wait_fit = 10, no_wait_fit = 50;  // the fit 0 to 99; above the second the change is at once
  int unrated_fit = 99;                        // no captain on the pitch
};
inline constexpr Numbers kPes;

}  // namespace pes::marking
