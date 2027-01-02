// The numbers of whether a keeper gets the ball at a frame. PES's own values. Lengths m, angles degrees.
#pragma once

namespace pes::keeper_claim {

struct Numbers {
  float hard_shot = 90, kmh = 3.6f;      // km/h: a faster ball is not asked of the motions
  float very_high = 4, high = 3.5f;      // m: the ball a frame later
  float level = 0.108685933f;          // m: ... or as high as at the asked frame
  float apart_more = 0.8f;               // m2: the ball leaves his run by this much more a frame later
  float turned_from_ball = 90;           // degrees
  float far_man = 1.8f, very_far_man = 5;  // of 0x140A4DCC0 (OPEN what it measures)
  float near_squared = 1.9599999f;            // m2
  float height_scale = 180;              // cm: his height over this is handed to PES's reach table
  float nearest_in_line = 20;            // degrees
};
inline constexpr Numbers kPes;

}  // namespace pes::keeper_claim
