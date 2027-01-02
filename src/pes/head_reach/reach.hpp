// How high a man reaches: by how tall he is and a rating from 40 to 99 (INF: his jump). 0x140A6DE20.
#pragma once
#include <cstdint>

namespace pes::head_reach {

struct Numbers {
  float least_rating = 40.0f, most_rating = 99.0f, rating_span = 59.0f;
  float least_cm = 150.0f, most_cm = 210.0f, cm_span = 60.0f;
  float short_base_m = 1.935f;    // a man of 150 cm at rating 40
  float tall_base_m = 2.335f;     // a man of 210 cm at rating 40
  float rating_m = 0.43499994f;   // added by the best rating
  float ball_radius_m = 0.10868593f, half_radius_m = 0.054342967f;
};

inline constexpr Numbers kNumbers{};

// `part` 0: the height the ball's middle must not pass (a radius under the reach); 1: the reach itself; else: half a radius under.
inline float Reach(float height_cm, float rating, int32_t part) {
  float jump = 0.0f, tall = 0.0f;
  if (kNumbers.least_rating < rating)
    jump = rating < kNumbers.most_rating ? (rating - kNumbers.least_rating) / kNumbers.rating_span : 1.0f;
  if (!(kNumbers.least_cm >= height_cm)) tall = height_cm < kNumbers.most_cm ? (height_cm - kNumbers.least_cm) / kNumbers.cm_span : 1.0f;
  const float gained = jump * 100.0f * kNumbers.rating_m / 100.0f;
  const float low = gained + kNumbers.short_base_m, high = gained + kNumbers.tall_base_m;
  const float reach = (high - low) * (tall * 100.0f) / 100.0f + low;
  if (part == 0) return reach - kNumbers.ball_radius_m;
  if (part == 1) return reach;
  return reach - kNumbers.half_radius_m;
}

}  // namespace pes::head_reach
