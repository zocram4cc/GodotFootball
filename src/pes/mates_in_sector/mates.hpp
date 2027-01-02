// How many of his own side will be near a man and in a sector (PES's count). No address of PES's here.
#pragma once

namespace pes::mates_in_sector {

// `Men` answers for place `i` (0..10) of his side. All are looked at "a lead" of so many ticks on.
template <class Men>
int CountOf(Men& men, bool whether_marked_or_not) {
  int count = 0;
  for (int i = 0; i < 11; ++i) {
    if (!men.IsAnotherMan(i)) continue;
    if (!whether_marked_or_not && !men.HasTheSidesFlag(i)) continue;  // OPEN what the flag says
    if (men.IsNearAhead(i) && men.IsInTheSector()) ++count;
  }
  return count;
}

}  // namespace pes::mates_in_sector
