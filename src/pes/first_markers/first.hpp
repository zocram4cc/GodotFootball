// Is a man one of the first few of his side, in the order 0x140A41CC0 ranks them? Its rules. No address of PES's here.
#pragma once
#include <cstdint>

namespace pes::first_markers {

inline constexpr int kAskedByCoach = 15;  // the coach's order that names a man (OPEN which)
inline constexpr int kLineOfTwo = 2;      // the kind of line whose men are ranked (OPEN)
inline constexpr float kNamed = 200.0f;   // on top for a man the order or the team names
inline constexpr int kSpared = 6;         // men on the pitch beyond which the few may be counted

// How many: 2 from attack level 3, 1 from level 1, none at 0.
inline uint8_t ByLevel(int level) { return level >= 3 ? 2 : level > 0 ? 1 : 0; }
// A role adds to a man's place along the pitch, metres (roles 5 to 9).
inline float RoleAdds(int role) {
  switch (role) {
    case 5: return 8.0f;
    case 6: return 10.0f;
    case 7: return 15.0f;
    case 8: return 18.0f;
    case 9: return 20.0f;
  }
  return 0.0f;
}

}  // namespace pes::first_markers
