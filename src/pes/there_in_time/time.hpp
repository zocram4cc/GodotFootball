// Whether a man is at a ball's place in time, and with how much to spare (PES's rules). No address of PES's here.
#pragma once

namespace pes::there_in_time {

struct Numbers {
  int action_left_out = 5;                       // OPEN name of the man's action
  float turned_within = 2.25f;                   // squared distance: nearer than this, facing away can still do
  float facing_away_deg = 157, aim_within_deg = 70;
  float low = 0.4f, high = 1.0f;                 // the ball's height: full reach below, none above
  float reach_per_low = 0.4f, reach_base = 0.3f, reach_extra = 0.2f;
  float angle_within = 4;                        // squared distance under which the angle cuts the reach
  float none_deg = 10, full_deg = 45;
  float there_already_squared = 0.09000000357627869f;
};
inline constexpr Numbers kPes;

// How far short of the place he need come, by the ball's height.
inline float ReachFor(float height, bool extra, const Numbers& n = kPes) {
  float low = 1;
  if (n.low < height) low = height < n.high ? (height - n.high) / -0.6000000238418579f : 0;
  float reach = low * n.reach_per_low + n.reach_base;
  if (extra) reach += n.reach_extra;
  return reach;
}

inline float ShareByAngle(float degrees, const Numbers& n = kPes) {
  if (!(n.none_deg < degrees)) return 0;
  return degrees >= n.full_deg ? 1 : (degrees - n.none_deg) / 35.0f;
}

}  // namespace pes::there_in_time
