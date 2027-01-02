// Whether a man is refused a place to run to around the noted target (PES's rules). No address of PES's here.
#pragma once
#include <cmath>

namespace pes::spot_refusal {

struct Numbers {
  float wide_short_of_m = 6;        // the target must be this far inside the field's +0x1C width (INF: the box's half width)
  float least_off_ahead_deg = 22;   // a place nearer to straight ahead of him than this is refused
  float least_off_centre_m = 8;      // he must be this far from the middle, sideways
  float most_target_off_deg = 30;   // the target must lie within this of straight ahead of him
  float ahead_margin = 4;           // what PES's "is it ahead" is asked with
  float closest_to_his_spot_m = 5;   // the place may not be this close, sideways, to the side's spot for him
  float far_from_target_across_m = 7, far_from_place_across_m = 3, most_place_off_deg = 14, least_off_for_far_deg = 35;
  float other_min = 60, other_max = 100;  // what PES's mate test is asked with (OPEN)
};
inline constexpr Numbers kPes;

// `He` answers about the man, the place and the mates. x runs up the pitch, z across it; angles in degrees.
template <class He>
bool IsRefused(He& he, const Numbers& n = kPes) {
  if (std::fabs(he.TargetAcross()) < he.WidthAt1C() - n.wide_short_of_m) return true;
  const float place_off = std::fabs(he.OffAhead(he.BearingToPlace()));
  if (n.least_off_ahead_deg > place_off) return true;
  const float at = he.HisAcross(), target = he.TargetAcross(), place = he.PlaceAcross();
  if (std::fabs(place) > std::fabs(at)) return true;
  if ((0 > at) != (0 > target)) return true;
  if (n.least_off_centre_m > std::fabs(at)) return true;
  if (std::fabs(he.OffAhead(he.BearingTargetToHim())) > n.most_target_off_deg) return true;
  if (!he.IsAheadOfHim(n.ahead_margin)) return true;
  if (n.closest_to_his_spot_m > std::fabs(he.SidesSpotForHimAcross() - he.PlaceAcross())) return true;
  const float target_to_place = he.BearingTargetToPlace();
  if (std::fabs(he.HisAcross() - he.TargetAcross()) > n.far_from_target_across_m && std::fabs(he.HisAcross() - he.PlaceAcross()) > n.far_from_place_across_m &&
      n.most_place_off_deg > std::fabs(he.OffAhead(target_to_place)) && place_off > n.least_off_for_far_deg)
    return true;
  // The first of the noted mates, in PES's order, who is flagged, ahead of the target and passes PES's test decides it.
  const int first = he.FirstMateWhoCould(n.ahead_margin, n.other_min, n.other_max);
  return first >= 0 && first != he.Number();
}

}  // namespace pes::spot_refusal
