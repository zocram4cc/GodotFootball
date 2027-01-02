// Whether a man takes part in the marking at a stopped ball (PES's rules). No address of PES's here; x runs up the pitch.
#pragma once
#include <cmath>

namespace pes::set_piece_near {

// PES's numbers of the stoppage (match +0x1554); which is which of football's is OPEN.
enum Stop : int { kStop2 = 2, kStop3 = 3, kStop4 = 4, kStop5 = 5 };
struct Numbers {
  int match_state = 3;             // only then (OPEN name of the state)
  float bonus_if_himself_m = 2;    // added to every reach when the other man asked about is he
  float reach_at_all_m = 60, reach_at_all_stop2_m = 26;
  float near_stop2_m = 14, near_stop4_m = 18, near_stop5_m = 20;
  float behind_spot_m = 15;        // stops 2 and 5: or this near the spot's line
  float stop4_short_of_box_m = 12; // stop 4: or not beyond the box line less this, toward the other end
};
inline constexpr Numbers kPes;

// `squared` is his noted squared distance (INF: from the ball's spot).
template <class Man>
bool TakesPart(Man& he, int stop, float squared, bool is_the_other, const Numbers& n = kPes) {
  const float bonus = is_the_other ? n.bonus_if_himself_m : 0;
  const auto within = [&](float metres) { return !(squared > (bonus + metres) * (bonus + metres)); };
  const float most = bonus + (stop == kStop2 ? n.reach_at_all_stop2_m : n.reach_at_all_m);
  if (squared > most * most) return false;
  he.Look();
  if (stop == kStop4) return within(n.near_stop4_m) || !(he.Sign() * he.Up() > n.stop4_short_of_box_m - he.BoxLine() + bonus);
  if (stop != kStop2 && stop != kStop5) return true;
  if (within(stop == kStop2 ? n.near_stop2_m : n.near_stop5_m)) return true;
  if (!(he.Up() * he.Sign() > he.SpotUp() * he.Sign())) return true;
  return !(std::fabs(he.SpotUp() - he.Up()) > bonus + n.behind_spot_m);
}

}  // namespace pes::set_piece_near
