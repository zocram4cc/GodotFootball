// The thought of switching the play (PES's rules). No address of PES's here; `Man` is the man as pes_adapter.cpp shows him.
#pragma once

namespace pes::carrier_change_sides {

struct Numbers {
  float least_m = 20;      // nearer than this it is no switch
  float facing_deg = 60;   // he must face within this of the pass
};

inline constexpr Numbers kPes;

// With a side change planned, the ball at his feet and the man it is meant for: a high pass to him.
template <class Man>
void ThinkOfSwitchingThePlay(Man& he, const Numbers& n = kPes) {
  if (!he.PlansASideChange() || !he.HasTheBall() || !he.AimsAtAMan()) return;
  if (n.least_m > he.PassDistance() || he.FacesMoreThanFromThePass(n.facing_deg)) return;
  he.PassHighToHim();
}

}  // namespace pes::carrier_change_sides
