// What 0x14062F8C0 holds fixed: which of two sides a man is still free to take (bit 1 and bit 2; which is which on the pitch is OPEN).
#pragma once

namespace pes::side_room {

struct Numbers {
  float square_deg = 55.0f;        // from the goal, his spot at most this far off square (less widen_deg)
  float widen_deg = 5.0f;          // dropped for a side the caller's flag holds on to
  float near_m = 4.0f;             // plus the margin: this near his target he is judged by the spot alone
  float margin_m = 1.2f;           // dropped by the caller's flag of the side
  float taken_m = 2.7f;            // plus the margin: the side's spot this near his target closes the side
  float toward_deg = 75.0f;        // his way to the target further off the team's way than this asks the spot too
};

inline constexpr Numbers kPes{};

}  // namespace pes::side_room
