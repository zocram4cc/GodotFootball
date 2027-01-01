// A test of a man while his side's man has the ball (PES's rules). No address of PES's here.
#pragma once

namespace pes::target_before_box {

struct Numbers {
  float short_of_the_box_m = 2;  // the side's noted place must not be beyond the box line less this
};

inline constexpr Numbers kPes;

// His side's man has the ball and passes PES's test, the place the analysis notes is not yet at the box, and his own class is 2 or above 3.
template <class Man>
bool Holds(Man& he, const Numbers& n = kPes) {
  if (!he.HasASideHolderThatPasses()) return false;  // OPEN what 0x140A63680 tests of the holder
  if (he.NotedPlaceUpThePitch() > he.BoxLine() - n.short_of_the_box_m) return false;
  const int of_him = he.SideClass();  // OPEN: the team's number for him (+0x4C00)
  return of_him > 1 && of_him != 3;
}

}  // namespace pes::target_before_box
