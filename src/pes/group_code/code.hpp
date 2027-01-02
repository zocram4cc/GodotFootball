// 0x14063D8E0: the code of a pair of a group (0 to 5) and a variant (2 to 5). Asked by 0x14063D3C0. What the codes stand for is OPEN.
#pragma once
#include <cstdint>

namespace pes::group_code {

// 0 to 0x13: each group has four codes; 0x14 for anything else.
constexpr uint32_t Code(uint32_t group, int32_t variant) {
  constexpr uint32_t kFirst[] = {0x10, 0x10, 0x00, 0x08, 0x04, 0x0C};  // of each group; groups 0 and 1 share theirs
  constexpr uint32_t kStep[] = {0, 2, 1, 3};                           // of variants 2, 3, 4, 5
  constexpr uint32_t kNone = 0x14;
  if (group > 5 || variant < 2 || variant > 5) return kNone;
  return kFirst[group] + kStep[variant - 2];
}
static_assert(Code(1, 2) == 0x10 && Code(0, 3) == 0x12 && Code(2, 4) == 1 && Code(3, 5) == 11 && Code(4, 3) == 6 && Code(5, 2) == 0xC);
static_assert(Code(6, 2) == 0x14 && Code(2, 6) == 0x14 && Code(2, -1) == 0x14);

}  // namespace pes::group_code
