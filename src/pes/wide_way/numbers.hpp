// Every number of 0x14059FC10.
#pragma once

namespace pes::wide_way {

struct Numbers {
  int barred_slot_kind = 2, other_barred_slot_kind = 4;  // of the word at the team's +0x290, 64 bytes a slot
  float off_the_attack_deg = 32.f;                       // the way leaves the team's way by at least this
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::wide_way
