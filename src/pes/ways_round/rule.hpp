// A step of the planning of a kick (0x1405BBC20, asked by 0x1405B98C0): two spots are found, the bearings to them noted,
// and the next question asked about them.
#pragma once

#include <cstdint>

#include "numbers.hpp"

namespace pes::ways_round {

// `He` does what is asked of PES.
template <class He>
bool Found(He& he, const Numbers& n, bool asked_for_none) {
  if (he.IsSwitchedOff()) return false;
  if (!he.FindTheSpots()) return false;
  he.LookAtHim();
  for (int i = 0; i < n.points; ++i) {
    he.NoteTheBearingFromTheCentre(i);
    he.NoteTheBearingFromTheStart(i);
  }
  if (!he.Holds()) return false;
  return !asked_for_none;
}

}  // namespace pes::ways_round
