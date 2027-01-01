// What a man's part is at a restart (0x1409F2620's rules), as PES numbers the parts. No address of PES's here.
#pragma once

namespace pes::restart_part {

inline constexpr int kNone = 0, kBeside = 1, kFirstAtOne = 0x16, kSecond = 0x17, kOther = 0x18, kPartAtFive = 0x2C, kPartAtFour = 0x34,
                     kLeadAlone = 4;
inline constexpr int kActionAtFour = 0x6D;  // a man told this at restart 4 gets the part 0x34 unless the team names him
inline constexpr int kHalted = 7;           // of the byte that silences restart 1, besides 0

}  // namespace pes::restart_part
