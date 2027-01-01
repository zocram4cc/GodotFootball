// Whether a man already near the noted target is one to join a chance there (PES's rules). No address of PES's here; x runs up the pitch.
#pragma once
#include <cmath>

namespace pes::near_the_target {

struct Numbers {
  float most_up_m = 7, most_across_m = 15;  // of him from the noted target
  float most_across_from_place_m = 12;      // of him from the place asked about
  int class_below = 7;                      // from this number of the side's for him (OPEN) the last look is skipped: yes
  float behind_by = -5;                     // what PES's last look is asked with
};
inline constexpr Numbers kPes;

template <class Man>
bool IsOne(Man& he, const Numbers& n = kPes) {
  if (he.CountOfSide() <= 0) return false;  // OPEN what PES counts
  he.Look();
  if (std::fabs(he.Up() - he.TargetUp()) > n.most_up_m) return false;
  if (std::fabs(he.Across() - he.TargetAcross()) > n.most_across_m) return false;
  if (std::fabs(he.PlaceAcross() - he.Across()) > n.most_across_from_place_m) return false;
  if (he.SideClass() >= n.class_below) return true;  // from this number on PES asks no more
  return he.PassesTheLastLook(n.behind_by);
}

}  // namespace pes::near_the_target
