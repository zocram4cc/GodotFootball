// The man a side's play is measured from (0x1405969B0's rules). No address of PES's here.
#pragma once
#include <cstdint>

namespace pes::side_man {

inline constexpr int kRestartOfTwo = 5;  // the rules' state in which two men are listed for the side (OPEN which restart)
inline constexpr int kListed = 2;
inline constexpr uint32_t kNobody = 255;
inline bool IsOfSide(uint32_t man, int side) { return man <= 21 && (int(man) >= 11 ? 1 : 0) == side; }

}  // namespace pes::side_man
