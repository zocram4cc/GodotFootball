// The numbers of the slide at the man with the ball (0x140972870), as PES has them. "Daring" is the caller's fourth argument, 0 to 3.
#pragma once
#include <cstdint>

namespace pes::defender_search {

struct SlideNumbers {
  float own_part_of_half_length = 3.0f;  // daring under 2: not on a point further towards the own side than a third of the half
  int stat_of_the_wait = 21;             // OPEN: which setting 0x1408CAF60 reads the range of; the man's byte is at +0x15
  float wait_s = 0.30000001192092896f;   // after an event (0x140A3E190) this long, and up to as much again by the ability
  float move_part_done = 0.699999988079071f;  // the carrier past this part of his move ...
  float move_turned_deg = 45.0f;         // ... and facing this far from where it takes him: no
  int8_t move_kind_never = 87;           // OPEN
  float reach_deg[4] = {90.0f, 105.0f, 120.0f, 135.0f};  // the point has to lie within this of the way to the man, by daring
  float least_43b8b0 = 1.0f;             // OPEN: 0x14043B8B0 of the two men
  float time_base = 1.7000000476837158f, time_per_daring = 0.20000000298023224f;  // 0x140A4DD60 has to be above this
  float ahead_ticks = 5.0f;              // where the carrier and the ball are this many frames on
  float ball_left_m[4] = {1.399999976158142f, 1.2000000476837158f, 1.100000023841858f, 0.8999999761581421f};  // the ball that far from him
  float behind_him_deg = 135.0f;         // not when he is further than this from where the man faces
  float line_half_width_m = 0.30000001192092896f;  // straight before or behind the carrier: only if nearer the ball
  float free_man_reach_deg = 60.0f, free_man_per_daring = 10.0f, free_man_base = 10.0f;  // arguments of 0x140A4F160
};
inline constexpr SlideNumbers kSlide{};

}  // namespace pes::defender_search
