// Every number of 0x14211D9C0. Angles in degrees: how far a way lies from the way he is going to move.
#pragma once

namespace pes::turn_too_far {

struct Numbers {
  int aimed_kind = 3;                  // of the intent whose way is measured
  int caught_kind = 3, fourth_kind = 4;  // of what 0x141052E30 answers
  float any_deg = 30.f;                // 0x141052E30 answers nothing
  float wide_deg = 120.f, middle_deg = 90.f, narrow_deg = 60.f, tight_deg = 30.f;
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::turn_too_far
