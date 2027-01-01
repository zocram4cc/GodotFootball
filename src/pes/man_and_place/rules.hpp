// The rules of 0x14052BDA0, each named after what it tests. Its one caller is the defensive shape (0x14052D350); what the answer means there is OPEN.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::man_and_place {

// The place is far from the man with the ball and behind him.
inline bool FarBehindTheHolder(float squared, float off_facing_deg) { return squared > kNumbers.far_from_holder_squared && off_facing_deg > kNumbers.behind_him_deg; }

// The role words (PES's player record, +0x20) whose record names a man to leave out.
inline bool NamesAMan(int32_t role) { return role >= 18 && (role <= 20 || role == 22 || uint32_t(role - 24) <= 1); }

}  // namespace pes::man_and_place
